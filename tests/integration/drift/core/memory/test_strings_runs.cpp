// Strings in the uses it is for: a workspace's qualified names held once, each entity and reference holding an id;
// the interners of a parallel phase merged after it. One test per verification of design/ds/memory.ds (the Strings
// requirements); titles cite MEMORY-TEST-CATALOGUE.md.
// @verifies VER-00599-1
#include <gtest/gtest.h>

#include <cstdint>
#include <new>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../../../../unit/drift/core/memory/memory_test_build.hpp"
#include "../../../../unit/drift/core/memory/memory_test_seam.hpp"
#include "drift/core/memory/LimitExceeded.hpp"
#include "drift/core/memory/Strings.hpp"

using drift::core::memory::LimitExceeded;
using drift::core::memory::Strings;
using drift::core::memory::testing::Seam;
using NameId = Strings::NameId;

namespace {

std::string qualified(std::size_t i) { return "shop@store::Class" + std::to_string(i) + "::member"; }

// what an interner holds, read through its public answers: to compare it with itself before an operation
struct Held {
  std::uint32_t size;
  std::size_t bytes;
  std::size_t slots;
  std::vector<std::string> texts;
  explicit Held(const Strings& s) : size(s.size()), bytes(s.blobBytes()), slots(s.slotCount()) {
    for (NameId id = 0; id < s.size(); ++id) texts.emplace_back(s.view(id));
  }
  void expectIn(const Strings& s) const {
    EXPECT_EQ(s.size(), size);
    EXPECT_EQ(s.blobBytes(), bytes);
    EXPECT_EQ(s.slotCount(), slots);
    for (NameId id = 0; id < size; ++id) {
      EXPECT_EQ(s.view(id), texts[id]);
      EXPECT_EQ(s.find(texts[id]), id);
    }
  }
};

}  // namespace

TEST(TestStringsRuns, EachDistinctTextIsInternedOnceAndNamedByADenseIdInArrivalOrder) {
  const std::vector<std::string> names = {
      "shop@store::Cart", "", std::string("a\0b", 3), "almac\xc3\xa9n", "shop@store", "shop@store::Cart", "shop", "",
      std::string("a\0b", 3)};
  Strings s(1, 1);
  std::vector<NameId> ids;
  for (const std::string& n : names) ids.push_back(s.intern(n));
  EXPECT_EQ(ids, (std::vector<NameId>{0, 1, 2, 3, 4, 0, 5, 1, 2}));  // repeats answer the first id
  EXPECT_EQ(s.size(), 6u);
}

TEST(TestStringsRuns, AViewOfItsOwnTextIsInternedWhileTheBlobGrows) {
  Strings s(1, 1);  // the blob grows many times below: some of these interns move it (catalogue AL7, AL8)
  NameId cut = s.intern(std::string(200, 'x') + "-tail");
  for (std::size_t i = 0; i < 3000; ++i) {
    EXPECT_EQ(s.intern(s.view(cut)), cut);  // its own text whole: the same id, nothing added
    if (s.view(cut).size() < 2) cut = s.intern(qualified(i) + std::string(100, 'y'));
    const std::string expected(s.view(cut).substr(1));
    const NameId added = s.intern(s.view(cut).substr(1));  // a new text whose bytes are the blob's own
    ASSERT_EQ(s.view(added), expected) << i;
    cut = added;
  }
}

// @verifies VER-00600-1
TEST(TestStringsRuns, ATextsIdIsFoundWithoutAddingItAndAnAbsentTextIsNone) {
  const Strings empty;
  EXPECT_EQ(empty.find(""), Strings::none());
  EXPECT_EQ(empty.find("shop"), Strings::none());
  Strings moved;
  Strings target(std::move(moved));
  EXPECT_EQ(moved.find("shop"), Strings::none());  // NOLINT(bugprone-use-after-move): a moved-from table has none

  Strings s;
  for (std::size_t i = 0; i < 1000; ++i) s.intern(qualified(i));
  const Held before(s);
  EXPECT_EQ(s.find(qualified(500)), 500u);
  EXPECT_EQ(s.find(qualified(1000)), Strings::none());
  EXPECT_EQ(s.find(""), Strings::none());
  EXPECT_EQ(s.find(qualified(5).substr(0, 10)), Strings::none());  // a prefix of a name is not the name
  before.expectIn(s);
}

// @verifies VER-00600-1
TEST(TestStringsRuns, TextsWithOneHashAreToldApartByTheirBytes) {
  DRIFT_REQUIRE_SEAM();
  Seam seam;
  seam.forceHash(0x5eed);  // every text hashes alike: only the length and the bytes tell them apart (catalogue SE4)
  Strings s(4, 16);
  const std::vector<std::string> texts = {"ab", "ba", "ac", "abc", "", "a", std::string("a\0", 2), "zz"};
  std::vector<NameId> ids;
  for (const std::string& t : texts) ids.push_back(s.intern(t));
  for (std::size_t i = 0; i < texts.size(); ++i) {
    EXPECT_EQ(ids[i], i);
    EXPECT_EQ(s.find(texts[i]), ids[i]) << i;
    EXPECT_EQ(s.view(ids[i]), texts[i]) << i;
    EXPECT_EQ(s.intern(texts[i]), ids[i]) << i;
  }
  EXPECT_EQ(s.find("ad"), Strings::none());  // one length, one hash, other bytes
  EXPECT_EQ(s.find("abd"), Strings::none());
  for (std::size_t i = 0; i < 200; ++i) s.intern(qualified(i));  // one probe chain, grown through rehashes
  EXPECT_EQ(s.find("ba"), 1u);
  EXPECT_EQ(s.find(qualified(199)), texts.size() + 199);
}

// @verifies VER-00601-1
TEST(TestStringsRuns, AnIdGivesBackItsExactBytes) {
  const std::vector<std::string> texts = {"", std::string("a\0b", 3), std::string("\xff\xfe\xc3", 3), "almac\xc3\xa9n",
                                          std::string(10000, 'q'), "a", "ab", "abc"};
  Strings s(1, 1);
  std::vector<NameId> ids;
  for (const std::string& t : texts) ids.push_back(s.intern(t));
  const std::size_t slots = s.slotCount();
  for (std::size_t i = 0; i < 5000; ++i) s.intern(qualified(i));  // the blob and the table grow
  EXPECT_GT(s.slotCount(), slots);
  for (std::size_t i = 0; i < texts.size(); ++i) EXPECT_EQ(s.view(ids[i]), std::string_view(texts[i])) << i;
}

// @verifies VER-00601-1
TEST(TestStringsRuns, AnIdPastTheSizeStopsInACheckedBuild) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Strings s;
    s.intern("only");
    volatile std::size_t n = s.view(1).size();
    static_cast<void>(n);
  });
  DRIFT_EXPECT_MISUSE_ABORTS({
    Strings s;
    s.intern("gone");
    s.reset();
    volatile std::size_t n = s.view(0).size();  // an id the reset forgot
    static_cast<void>(n);
  });
}

// @verifies VER-00602-1
TEST(TestStringsRuns, AResetForgetsEveryNameAndAReloadOfTheSameNamesRehashesNothing) {
  Strings s(16, 64);
  for (std::size_t i = 0; i < 5000; ++i) s.intern(qualified(i));
  const std::size_t slots = s.slotCount();
  s.reset();
  EXPECT_EQ(s.size(), 0u);
  EXPECT_EQ(s.blobBytes(), 0u);
  EXPECT_EQ(s.slotCount(), slots);
  EXPECT_EQ(s.find(qualified(0)), Strings::none());
  for (std::size_t i = 0; i < 5000; ++i) ASSERT_EQ(s.intern(qualified(i)), i);  // the next reload: ids from 0
  EXPECT_EQ(s.slotCount(), slots);  // and no rehash
}

// @verifies VER-00603-1
TEST(TestStringsRuns, TheEstimatedNumberOfNamesInternsWithoutARehash) {
  for (std::size_t estimate : {0u, 1u, 7u, 64u, 1000u, 4096u}) {
    Strings s(estimate, 16);
    const std::size_t slots = s.slotCount();
    for (std::size_t i = 0; i < estimate; ++i) s.intern(qualified(i));
    EXPECT_EQ(s.slotCount(), slots) << estimate;
    std::size_t i = estimate;
    while (s.slotCount() == slots) s.intern(qualified(i++));  // past the bound: one rehash
    EXPECT_EQ(s.slotCount(), slots * 2) << estimate;
    EXPECT_LT(std::size_t{s.size()} * 4, s.slotCount() * 3) << estimate;  // under three quarters (CST-00059-1)
  }
}

// @verifies VER-00604-1
TEST(TestStringsRuns, AbsorbingInOrderGivesTheIdsOneInternerWouldGive) {
  std::vector<std::string> all;
  for (std::size_t i = 0; i < 2000; ++i) all.push_back(qualified(i * 31 % 700));  // repeats across the parts
  Strings one;
  for (const std::string& t : all) one.intern(t);
  for (std::size_t parts : {1u, 2u, 8u}) {
    std::vector<Strings> workers(parts);
    for (std::size_t i = 0; i < all.size(); ++i) workers[i * parts / all.size()].intern(all[i]);
    Strings merged;
    for (const Strings& w : workers) {
      const auto map = merged.absorb(w);
      ASSERT_EQ(map.size(), w.size());
      for (NameId id = 0; id < w.size(); ++id) ASSERT_EQ(merged.view(map[id]), w.view(id));
    }
    ASSERT_EQ(merged.size(), one.size()) << parts;
    for (NameId id = 0; id < one.size(); ++id) ASSERT_EQ(merged.view(id), one.view(id)) << parts << " " << id;
  }
  const std::uint32_t names = one.size();
  const std::size_t bytes = one.blobBytes();
  const auto self = one.absorb(one);  // into itself: every id to itself, no name added
  ASSERT_EQ(self.size(), names);
  for (NameId id = 0; id < names; ++id) EXPECT_EQ(self[id], id);
  EXPECT_EQ(one.size(), names);
  EXPECT_EQ(one.blobBytes(), bytes);  // its table may grow: absorb makes room for every name first
}

// @verifies VER-00605-1
TEST(TestStringsRuns, AFailedInternLeavesEveryNameAsItWas) {
  DRIFT_REQUIRE_SEAM();
  // an intern that rehashes and grows the columns, failed at each block it takes in turn (catalogue E3, SE1): the
  // names a table of this estimate holds before its next intern rehashes, found on a trial table
  std::size_t held = 0;
  {
    Strings trial(8, 8);
    const std::size_t slots = trial.slotCount();
    while (trial.slotCount() == slots) trial.intern(qualified(held++));
    --held;  // the intern that rehashed is the one to fail
  }
  std::size_t failures = 0;
  for (std::size_t nth = 1;; ++nth) {
    Strings s(8, 8);
    for (std::size_t i = 0; i < held; ++i) s.intern(qualified(i));
    const Held before(s);
    Seam seam;
    seam.failAt(nth);
    try {
      s.intern(qualified(held) + std::string(4096, 'z'));  // rehashes, and grows the blob too
    } catch (const std::bad_alloc&) {
      ++failures;
      before.expectIn(s);
      continue;
    }
    EXPECT_EQ(s.size(), held + 1);  // no failure left to inject: it went through
    EXPECT_EQ(s.find(qualified(held) + std::string(4096, 'z')), held);
    break;
  }
  EXPECT_GE(failures, 2u);  // the new table and at least one grown column

  std::size_t absorbFailures = 0;
  for (std::size_t nth = 1;; ++nth) {
    Strings s(4, 16);
    s.intern("kept");
    Strings other;
    for (std::size_t i = 0; i < 300; ++i) other.intern(qualified(i));
    const Held before(s);
    Seam seam;
    seam.failAt(nth);
    try {
      s.absorb(other);
    } catch (const std::bad_alloc&) {
      ++absorbFailures;
      before.expectIn(s);
      continue;
    }
    EXPECT_EQ(s.size(), 301u);
    break;
  }
  EXPECT_GE(absorbFailures, 1u);
}

// @verifies VER-00606-1
TEST(TestStringsRuns, PastTheLimitsInterningThrowsLimitExceeded) {
  DRIFT_REQUIRE_SEAM();
  {
    Seam seam;
    seam.lowerReach("Strings names", 3);  // the name limit, lowered (catalogue LM9)
    Strings s;
    s.intern("a");
    s.intern("b");
    s.intern("c");
    const Held before(s);
    EXPECT_EQ(s.intern("a"), 0u);  // a name it holds takes no room
    try {
      s.intern("d");
      ADD_FAILURE() << "a name past the limit was interned";
    } catch (const LimitExceeded& e) {
      EXPECT_EQ(e.type(), "Strings names");
      EXPECT_EQ(e.limit(), 3u);
    }
    before.expectIn(s);
    Strings other;
    other.intern("e");
    EXPECT_THROW(s.absorb(other), LimitExceeded);
    before.expectIn(s);
  }
  {
    Seam seam;
    seam.lowerReach("Strings bytes", 10);  // the bytes of text, lowered
    Strings s;
    s.intern("12345");
    s.intern("6789");
    const Held before(s);
    EXPECT_NO_THROW(s.intern("0"));  // the tenth byte: the last the limit allows
    const Held full(s);
    try {
      s.intern("x");
      ADD_FAILURE() << "a text past the byte limit was interned";
    } catch (const LimitExceeded& e) {
      EXPECT_EQ(e.type(), "Strings bytes");
      EXPECT_EQ(e.limit(), 10u);
      EXPECT_EQ(e.requested(), 11u);
    }
    full.expectIn(s);
    EXPECT_NO_THROW(s.intern(""));  // the empty text takes no byte
    static_cast<void>(before);
  }
}

// Names it already holds take no room, through an absorb as through an intern: a table at its name limit absorbs
// itself and a worker's table of names it holds (found red on 7d3c06b, fixed in eca8f23: absorb makes room only for
// the names it lacks).
// @verifies VER-00604-1
TEST(TestStringsRuns, AFullTableAbsorbsTheNamesItHolds) {
  DRIFT_REQUIRE_SEAM();
  Seam seam;
  seam.lowerReach("Strings names", 3);
  Strings s;
  s.intern("a");
  s.intern("b");
  s.intern("c");
  const Held before(s);
  Strings same;  // the merge of a worker that met only names the table holds
  same.intern("c");
  same.intern("a");
  EXPECT_NO_THROW(s.absorb(same));
  EXPECT_NO_THROW(s.absorb(s));
  before.expectIn(s);
}
