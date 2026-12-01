// Strings: interned names as plain data, a dense id per distinct text in arrival order, a view per id.
// Unit tests per function and per invariant (MEMORY-TEST-CATALOGUE.md: aliasing AL7-AL10, lifetimes L3/L5/L9, moves
// L17), written against w2:p3's design (design/ds/memory.ds, REQ-00540-1..REQ-00547-1, CST-00059-1) and the Owner's
// decisions of 2026-12-01: a misuse aborts in a checked build, a limit throws LimitExceeded.
#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "drift/core/memory/Strings.hpp"
#include "memory_test_build.hpp"

using drift::core::memory::Strings;
using NameId = Strings::NameId;

namespace {

class TestStrings : public ::testing::Test {
 protected:
  static std::string name(std::size_t i) { return "pkg@module::Class" + std::to_string(i) + "::member"; }
  // the load bound every step keeps (CST-00059-1): under three quarters full
  static bool underThreeQuarters(const Strings& s) { return std::size_t{s.size()} * 4 < s.slotCount() * 3; }
};

// ---- intern, find, view (REQ-00540-1, REQ-00541-1, REQ-00542-1)

TEST_F(TestStrings, EachDistinctTextHasADenseIdInArrivalOrderAndTheSameIdAgain) {
  Strings s;
  EXPECT_EQ(s.intern("b"), 0u);
  EXPECT_EQ(s.intern("a"), 1u);
  EXPECT_EQ(s.intern("b"), 0u);
  EXPECT_EQ(s.intern("c"), 2u);
  EXPECT_EQ(s.intern("a"), 1u);
  EXPECT_EQ(s.size(), 3u);
}

TEST_F(TestStrings, AFindAnswersTheIdOrNoneAndChangesNothing) {
  Strings s;
  s.intern("x");
  s.intern("y");
  const std::size_t bytes = s.blobBytes();
  const std::size_t slots = s.slotCount();
  EXPECT_EQ(s.find("y"), 1u);
  EXPECT_EQ(s.find("z"), Strings::none());
  EXPECT_EQ(s.find("xy"), Strings::none());  // the blob holds "xy" as bytes, not as a name
  EXPECT_EQ(s.size(), 2u);
  EXPECT_EQ(s.blobBytes(), bytes);
  EXPECT_EQ(s.slotCount(), slots);
}

TEST_F(TestStrings, AFindInAnEmptyInternerIsNone) {
  const Strings s;
  EXPECT_EQ(s.find(""), Strings::none());
  EXPECT_EQ(s.find("anything"), Strings::none());
}

TEST_F(TestStrings, NoneNamesNothing) {  // CST-00055-1: 0xFFFFFFFF is never an id
  EXPECT_EQ(Strings::none(), 0xFFFFFFFFu);
}

TEST_F(TestStrings, AViewGivesBackTheExactBytes) {
  const std::vector<std::string> texts = {
      "",                                   // the empty text is a name like any other
      std::string("a\0b", 3),               // an embedded zero byte
      std::string("\xff\xfe\xc3", 3),       // not UTF-8
      "almac\xc3\xa9n",                     // UTF-8
      std::string(10000, 'q'),              // long
      "a", "ab", "abc",                     // texts that share a prefix
  };
  Strings s(2, 4);  // small estimates: the blob and the table grow while these are interned
  std::vector<NameId> ids;
  for (const std::string& t : texts) ids.push_back(s.intern(t));
  for (std::size_t i = 0; i < texts.size(); ++i) {
    EXPECT_EQ(s.view(ids[i]), std::string_view(texts[i])) << i;
    EXPECT_EQ(s.find(texts[i]), ids[i]) << i;
  }
}

TEST_F(TestStrings, TheEmptyTextIsInternedOnce) {
  Strings s;
  EXPECT_EQ(s.find(""), Strings::none());
  const NameId empty = s.intern("");
  EXPECT_EQ(s.intern(std::string_view()), empty);
  EXPECT_EQ(s.view(empty).size(), 0u);
}

TEST_F(TestStrings, TextsInOneSlotAreToldApartByTheirBytes) {
  Strings s(1, 1);  // a table of few slots: most texts share a probe sequence
  std::vector<std::string> texts;
  for (int i = 0; i < 2000; ++i) texts.push_back(std::string(1 + i % 3, static_cast<char>('a' + i % 26)) +
                                                std::to_string(i / 78));
  std::vector<NameId> ids;
  for (const std::string& t : texts) ids.push_back(s.intern(t));
  for (std::size_t i = 0; i < texts.size(); ++i) {
    EXPECT_EQ(s.find(texts[i]), ids[i]);
    EXPECT_EQ(s.view(ids[i]), texts[i]);
  }
}

TEST_F(TestStrings, IdsDoNotDependOnTheTableSize) {  // the order of arrival, never the hash or the slot
  Strings small(1, 1);
  Strings large(100000, 1 << 20);
  for (std::size_t i = 0; i < 3000; ++i) {
    const std::string t = name(i * 7919 % 1000);  // repeats among them
    EXPECT_EQ(small.intern(t), large.intern(t)) << t;
  }
  EXPECT_EQ(small.size(), large.size());
}

TEST_F(TestStrings, AZeroEstimateStillInterns) {
  Strings s(0, 0);
  EXPECT_EQ(s.intern("first"), 0u);
  EXPECT_EQ(s.intern("second"), 1u);
  EXPECT_EQ(s.view(1), "second");
}

// ---- the table: sized by the estimate, under three quarters, kept by a reset (REQ-00543-1, REQ-00544-1)

TEST_F(TestStrings, TheEstimatedNumberOfNamesInternsWithoutGrowingTheTable) {
  for (std::size_t estimate : {1u, 7u, 64u, 1000u, 4096u}) {
    Strings s(estimate, 16);
    const std::size_t slots = s.slotCount();
    for (std::size_t i = 0; i < estimate; ++i) s.intern(name(i));
    EXPECT_EQ(s.slotCount(), slots) << estimate;
  }
}

TEST_F(TestStrings, TheTableGrowsPastItsBoundAndStaysUnderThreeQuarters) {
  Strings s(8, 16);
  const std::size_t slots = s.slotCount();
  for (std::size_t i = 0; i < 20000; ++i) {
    s.intern(name(i));
    ASSERT_TRUE(underThreeQuarters(s)) << i;
    ASSERT_EQ(s.slotCount() & (s.slotCount() - 1), 0u) << "the table is a power of two";
  }
  EXPECT_GT(s.slotCount(), slots);
}

TEST_F(TestStrings, AResetForgetsEveryNameAndKeepsTheTable) {
  Strings s(16, 64);
  for (std::size_t i = 0; i < 5000; ++i) s.intern(name(i));
  const std::size_t slots = s.slotCount();
  s.reset();
  EXPECT_EQ(s.size(), 0u);
  EXPECT_EQ(s.blobBytes(), 0u);
  EXPECT_EQ(s.slotCount(), slots);
  EXPECT_EQ(s.find(name(0)), Strings::none());
  for (std::size_t i = 0; i < 5000; ++i) EXPECT_EQ(s.intern(name(i)), i);  // ids start again at 0
  EXPECT_EQ(s.slotCount(), slots);  // the same names: no rehash
}

// ---- aliasing: a text that is the interner's own bytes (AL7, AL8, AL10)

TEST_F(TestStrings, InterningItsOwnViewAnswersItsIdAndAddsNothing) {
  Strings s(1, 1);
  for (std::size_t i = 0; i < 500; ++i) s.intern(name(i));
  const std::size_t bytes = s.blobBytes();
  for (NameId id = 0; id < 500; ++id) EXPECT_EQ(s.intern(s.view(id)), id);
  EXPECT_EQ(s.blobBytes(), bytes);
  EXPECT_EQ(s.size(), 500u);
}

TEST_F(TestStrings, APartOfItsOwnTextIsReadBeforeTheBlobMoves) {
  Strings s(1, 1);  // the blob grows many times below: some of these interns move it
  NameId cut = s.intern(std::string(200, 'x') + "-tail");
  for (std::size_t i = 0; i < 3000; ++i) {
    if (s.view(cut).size() < 2) cut = s.intern(name(i) + std::string(100, 'y'));
    const std::string expected(s.view(cut).substr(1));
    const NameId added = s.intern(s.view(cut).substr(1));  // a new text whose bytes are the blob's own
    ASSERT_EQ(s.view(added), expected) << i;
    cut = added;
  }
}

TEST_F(TestStrings, AFindWithItsOwnViewChangesNothing) {
  Strings s;
  s.intern("a");
  s.intern("b");
  EXPECT_EQ(s.find(s.view(1)), 1u);
  EXPECT_EQ(s.size(), 2u);
}

// ---- absorb (REQ-00545-1)

TEST_F(TestStrings, AnAbsorbMapsTheOthersIdsInTheOthersOrder) {
  Strings mine;
  mine.intern("x");
  mine.intern("y");
  Strings theirs;
  theirs.intern("y");
  theirs.intern("z");
  theirs.intern("x");
  const auto map = mine.absorb(theirs);
  ASSERT_EQ(map.size(), 3u);
  EXPECT_EQ(map[0], 1u);  // their y is my 1
  EXPECT_EQ(map[1], 2u);  // their z is new: my 2
  EXPECT_EQ(map[2], 0u);  // their x is my 0
  EXPECT_EQ(mine.size(), 3u);
  EXPECT_EQ(mine.view(2), "z");
  EXPECT_EQ(theirs.size(), 3u);  // the other is read, never changed
  EXPECT_EQ(theirs.view(1), "z");
}

TEST_F(TestStrings, AbsorbingInOrderGivesTheIdsOneInternerWouldGive) {
  std::vector<std::string> all;
  for (std::size_t i = 0; i < 2000; ++i) all.push_back(name(i * 31 % 700));  // repeats across the parts
  Strings one;
  for (const std::string& t : all) one.intern(t);
  for (std::size_t parts : {1u, 2u, 3u, 8u}) {
    std::vector<Strings> workers(parts);
    for (std::size_t i = 0; i < all.size(); ++i) workers[i * parts / all.size()].intern(all[i]);
    Strings merged;
    for (const Strings& w : workers) merged.absorb(w);
    ASSERT_EQ(merged.size(), one.size()) << parts;
    for (NameId id = 0; id < one.size(); ++id) ASSERT_EQ(merged.view(id), one.view(id)) << parts << " " << id;
  }
}

TEST_F(TestStrings, AbsorbingItselfMapsEveryIdToItselfAndAddsNothing) {
  Strings s(1, 1);
  for (std::size_t i = 0; i < 300; ++i) s.intern(name(i));
  const std::size_t bytes = s.blobBytes();
  const auto map = s.absorb(s);
  ASSERT_EQ(map.size(), 300u);
  for (NameId id = 0; id < 300; ++id) EXPECT_EQ(map[id], id);
  EXPECT_EQ(s.size(), 300u);
  EXPECT_EQ(s.blobBytes(), bytes);
}

TEST_F(TestStrings, AbsorbingAnEmptyInternerAddsNothingAndAnEmptyOneTakesEverything) {
  Strings full;
  full.intern("a");
  full.intern("b");
  const Strings empty;
  EXPECT_EQ(full.absorb(empty).size(), 0u);
  EXPECT_EQ(full.size(), 2u);
  Strings fresh;
  const auto map = fresh.absorb(full);
  ASSERT_EQ(map.size(), 2u);
  EXPECT_EQ(map[0], 0u);
  EXPECT_EQ(map[1], 1u);
  EXPECT_EQ(fresh.view(1), "b");
}

// ---- lifetimes (the design's table: ids survive every intern; a view dies with an intern that moves the blob)

TEST_F(TestStrings, IdsNameTheSameTextsAfterTheBlobAndTheTableGrow) {
  Strings s(1, 1);
  const NameId early = s.intern("early");
  for (std::size_t i = 0; i < 20000; ++i) s.intern(name(i));
  EXPECT_EQ(s.view(early), "early");
  EXPECT_EQ(s.find("early"), early);
}

TEST_F(TestStrings, AViewSurvivesFindsAndInternsOfTextsItHolds) {  // L5: nothing is written, nothing moves
  Strings s(1, 1);
  for (std::size_t i = 0; i < 100; ++i) s.intern(name(i));
  const std::string_view v = s.view(42);
  for (std::size_t i = 0; i < 100; ++i) {
    s.find(name(i));
    s.intern(name(i));
  }
  EXPECT_EQ(v.data(), s.view(42).data());
  EXPECT_EQ(v, name(42));
}

TEST_F(TestStrings, AViewDiesWhenAnInternMovesTheBlob) {  // L3
  DRIFT_EXPECT_USE_AFTER_FREE({
    Strings s(1, 1);
    s.intern("first");
    const std::string_view v = s.view(0);
    for (std::size_t i = 0; i < 10000; ++i) s.intern(name(i));  // the blob moves
    volatile char read = v[0];
    static_cast<void>(read);
  });
}

// ---- copies and moves (CST-00052-1)

TEST_F(TestStrings, ACopyIsAnInternerOfItsOwn) {
  Strings source;
  source.intern("a");
  Strings copy = source;
  copy.intern("b");
  source.intern("c");
  EXPECT_EQ(copy.view(1), "b");
  EXPECT_EQ(source.view(1), "c");
  EXPECT_EQ(copy.find("c"), Strings::none());
}

TEST_F(TestStrings, AMovedInternerKeepsItsNamesAndTheSourceIsEmptyAndUsable) {
  Strings source;
  for (std::size_t i = 0; i < 1000; ++i) source.intern(name(i));
  Strings target(std::move(source));
  EXPECT_EQ(target.size(), 1000u);
  EXPECT_EQ(target.find(name(999)), 999u);
  EXPECT_EQ(source.size(), 0u);  // NOLINT(bugprone-use-after-move): the moved-from state is what is tested
  EXPECT_EQ(source.find(name(0)), Strings::none());
  EXPECT_EQ(source.intern("again"), 0u);
  EXPECT_EQ(source.view(0), "again");
  Strings assigned;
  assigned.intern("old");
  assigned = std::move(target);
  EXPECT_EQ(assigned.find("old"), Strings::none());
  EXPECT_EQ(assigned.view(5), name(5));
  EXPECT_EQ(target.intern("x"), 0u);  // NOLINT(bugprone-use-after-move)
}

// ---- misuse: refused in a checked build (CST-00057-1; D1/D2)

TEST_F(TestStrings, AViewOfAnIdPastTheNamesIsRefused) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Strings s;
    s.intern("only");
    volatile std::size_t n = s.view(1).size();
    static_cast<void>(n);
  });
}

TEST_F(TestStrings, AViewOfNoneIsRefused) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Strings s;
    s.intern("only");
    volatile std::size_t n = s.view(Strings::none()).size();
    static_cast<void>(n);
  });
}

TEST_F(TestStrings, AViewOfAnIdForgottenByAResetIsRefused) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Strings s;
    s.intern("gone");
    s.reset();
    volatile std::size_t n = s.view(0).size();
    static_cast<void>(n);
  });
}

}  // namespace
