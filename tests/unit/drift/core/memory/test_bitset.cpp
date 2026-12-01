// Bitset: a dense set over the ids below its size, one bit per id in 64-bit words; the bits past the size are clear.
// Unit tests per function and per invariant (MEMORY-TEST-CATALOGUE.md: aliasing AL13/AL14, limits LM7/LM8, moves
// L17), written against w2:p3's design (design/ds/memory.ds, REQ-00560-1..REQ-00566-1, CST-00058-1) and the Owner's
// decisions of 2026-12-01: a misuse (an id past the size, a set of another size) aborts in a checked build.
#include <gtest/gtest.h>

#include <cstdint>
#include <set>
#include <utility>
#include <vector>

#include "drift/core/memory/Bitset.hpp"
#include "memory_test_build.hpp"

using drift::core::memory::Bitset;

namespace {

class TestBitset : public ::testing::Test {
 protected:
  static Bitset of(std::uint32_t size, const std::set<std::uint32_t>& ids) {
    Bitset b(size);
    for (std::uint32_t id : ids) b.set(id);
    return b;
  }
  static std::vector<std::uint32_t> members(const Bitset& b) {
    std::vector<std::uint32_t> m;
    b.forEach([&m](std::uint32_t id) { m.push_back(id); });
    return m;
  }
  static std::vector<std::uint32_t> sorted(const std::set<std::uint32_t>& ids) { return {ids.begin(), ids.end()}; }
  // the sizes around word boundaries every case runs at
  static std::vector<std::uint32_t> sizes() { return {1, 2, 63, 64, 65, 127, 128, 129, 200, 1000}; }
};

// ---- set, clear, test, count (REQ-00560-1)

TEST_F(TestBitset, IdsAreSetClearedAndTestedAtWordBoundariesAndBothEnds) {
  for (std::uint32_t size : sizes()) {
    Bitset b(size);
    std::set<std::uint32_t> model;
    for (std::uint32_t id : {0u, 1u, 62u, 63u, 64u, 65u, 127u, 128u, size - 1}) {
      if (id >= size) continue;
      b.set(id);
      model.insert(id);
    }
    for (std::uint32_t id = 0; id < size; ++id) ASSERT_EQ(b.test(id), model.count(id) == 1) << size << " " << id;
    EXPECT_EQ(b.count(), model.size()) << size;
    b.clear(0);
    b.clear(size - 1);
    model.erase(0);
    model.erase(size - 1);
    EXPECT_EQ(members(b), sorted(model)) << size;
  }
}

TEST_F(TestBitset, SettingOrClearingTwiceIsLikeOnce) {
  Bitset b(100);
  b.set(70);
  b.set(70);
  EXPECT_EQ(b.count(), 1u);
  b.clear(70);
  b.clear(70);
  b.clear(3);  // never set
  EXPECT_EQ(b.count(), 0u);
}

TEST_F(TestBitset, ANewSetIsEmptyAtItsSize) {
  for (std::uint32_t size : sizes()) {
    const Bitset b(size);
    EXPECT_EQ(b.size(), size);
    EXPECT_EQ(b.count(), 0u);
    EXPECT_TRUE(members(b).empty());
  }
}

TEST_F(TestBitset, ASetOfSizeZeroHoldsNothingAndTakesPartInTheAlgebra) {
  Bitset a(0);
  const Bitset b(0);
  EXPECT_EQ(a.size(), 0u);
  EXPECT_EQ(a.count(), 0u);
  EXPECT_TRUE(members(a).empty());
  a.unite(b);
  a.intersect(b);
  a.subtract(b);
  EXPECT_TRUE(a == b);
}

TEST_F(TestBitset, EveryIdOfAFullSetIsCounted) {
  for (std::uint32_t size : sizes()) {
    Bitset b(size);
    for (std::uint32_t id = 0; id < size; ++id) b.set(id);
    EXPECT_EQ(b.count(), size);
    EXPECT_EQ(members(b).size(), size);
  }
}

// ---- unite, intersect, subtract (REQ-00561-1; aliasing AL13)

TEST_F(TestBitset, SetsOfOneSizeAreUnitedIntersectedAndSubtracted) {
  for (std::uint32_t size : sizes()) {
    std::set<std::uint32_t> left, right;
    for (std::uint32_t id = 0; id < size; ++id) {
      if (id % 3 == 0) left.insert(id);
      if (id % 5 == 0 || id == size - 1) right.insert(id);
    }
    std::set<std::uint32_t> united = left, crossed, minus;
    united.insert(right.begin(), right.end());
    for (std::uint32_t id : left) (right.count(id) ? crossed : minus).insert(id);

    Bitset u = of(size, left);
    u.unite(of(size, right));
    EXPECT_EQ(members(u), sorted(united)) << size;
    Bitset i = of(size, left);
    i.intersect(of(size, right));
    EXPECT_EQ(members(i), sorted(crossed)) << size;
    Bitset s = of(size, left);
    s.subtract(of(size, right));
    EXPECT_EQ(members(s), sorted(minus)) << size;
  }
}

TEST_F(TestBitset, TheOtherSetIsReadAndNeverChanged) {
  Bitset a = of(100, {1, 2});
  const Bitset b = of(100, {2, 99});
  a.unite(b);
  a.subtract(b);
  a.intersect(b);
  EXPECT_EQ(members(b), (std::vector<std::uint32_t>{2, 99}));
}

TEST_F(TestBitset, ASetUnitedOrIntersectedWithItselfIsUnchangedAndSubtractedFromItselfIsEmpty) {
  for (std::uint32_t size : sizes()) {
    Bitset b = of(size, {0, size / 2, size - 1});
    const std::vector<std::uint32_t> before = members(b);
    b.unite(b);
    EXPECT_EQ(members(b), before) << size;
    b.intersect(b);
    EXPECT_EQ(members(b), before) << size;
    b.subtract(b);
    EXPECT_EQ(b.count(), 0u) << size;
  }
}

// ---- forEach (REQ-00562-1; aliasing AL14)

TEST_F(TestBitset, MembersAreVisitedInAscendingOrderWhateverOrderTheyWereSetIn) {
  Bitset b(1000);
  for (std::uint32_t id : {999u, 0u, 500u, 64u, 63u, 128u, 1u}) b.set(id);
  EXPECT_EQ(members(b), (std::vector<std::uint32_t>{0, 1, 63, 64, 128, 500, 999}));
}

TEST_F(TestBitset, AMemberAloneInTheLastWordIsVisited) {
  Bitset b(1000);
  b.set(999);
  EXPECT_EQ(members(b), (std::vector<std::uint32_t>{999}));
}

TEST_F(TestBitset, AFunctionVisitingTheMembersMayReadTheSet) {
  const Bitset b = of(130, {3, 70, 129});
  std::uint32_t seen = 0;
  b.forEach([&](std::uint32_t id) {
    EXPECT_TRUE(b.test(id));
    EXPECT_EQ(b.count(), 3u);
    ++seen;
  });
  EXPECT_EQ(seen, 3u);
}

// Whether the function may change the set while it is visited (clear the member it is given, set a later one) is the
// design's forEach mutation rule (HLD change 9), not written yet: its tests follow the rule once it is.

// ---- resize (REQ-00563-1, REQ-00564-1)

TEST_F(TestBitset, AResizeToTheSameSizeEmptiesTheSetInPlace) {
  Bitset b = of(1000, {1, 500, 999});
  const std::size_t relocations = b.relocations();
  b.resize(1000);
  EXPECT_EQ(b.size(), 1000u);
  EXPECT_EQ(b.count(), 0u);
  EXPECT_EQ(b.relocations(), relocations);
}

TEST_F(TestBitset, AResizeSmallerEmptiesTheSetAndGrowsNothingAndBackToTheSizeItHadGrowsNothingEither) {
  Bitset b = of(1000, {1, 500, 999});
  const std::size_t relocations = b.relocations();
  b.resize(70);
  EXPECT_EQ(b.size(), 70u);
  EXPECT_EQ(b.count(), 0u);
  for (std::uint32_t id = 0; id < 70; ++id) EXPECT_FALSE(b.test(id));
  b.resize(1000);
  EXPECT_EQ(b.count(), 0u);
  EXPECT_FALSE(b.test(500));  // a member before the shrink does not come back
  EXPECT_EQ(b.relocations(), relocations);
}

TEST_F(TestBitset, AResizeLargerEmptiesTheSetAtItsNewSize) {
  Bitset b = of(10, {9});
  b.resize(10000);
  EXPECT_EQ(b.size(), 10000u);
  EXPECT_EQ(b.count(), 0u);
  b.set(9999);
  EXPECT_EQ(members(b), (std::vector<std::uint32_t>{9999}));
}

// ---- the bits past the size stay clear (CST-00058-1)

TEST_F(TestBitset, NoOperationLeavesAMemberPastTheSize) {
  for (std::uint32_t size : {1u, 63u, 65u, 129u}) {  // sizes whose last word has unused bits
    Bitset full(size);
    for (std::uint32_t id = 0; id < size; ++id) full.set(id);
    Bitset b = full;
    b.unite(full);
    EXPECT_EQ(b.count(), size);
    b.subtract(Bitset(size));
    b.intersect(full);
    EXPECT_EQ(b.count(), size);
    EXPECT_EQ(members(b).back(), size - 1);
    b.resize(size);
    EXPECT_EQ(b.count(), 0u);
  }
}

TEST_F(TestBitset, AShrinkLeavesNoMemberInTheWordItCuts) {
  Bitset b(128);
  for (std::uint32_t id = 0; id < 128; ++id) b.set(id);
  b.resize(65);  // the second word keeps one id; ids 65..127 were members in it
  for (std::uint32_t id = 0; id < 65; ++id) b.set(id);
  EXPECT_EQ(b.count(), 65u);
  EXPECT_TRUE(b == of(65, [] {
    std::set<std::uint32_t> all;
    for (std::uint32_t id = 0; id < 65; ++id) all.insert(id);
    return all;
  }()));
}

// ---- equality (REQ-00565-1)

TEST_F(TestBitset, SetsOfOneSizeWithTheSameMembersAreEqualHoweverTheyWereBuilt) {
  Bitset direct = of(200, {5, 64, 199});
  Bitset algebra = of(200, {5, 6, 199});
  algebra.subtract(of(200, {6}));
  algebra.unite(of(200, {64}));
  Bitset resized = of(500, {1, 2, 3});
  resized.resize(200);
  resized.set(199);
  resized.set(64);
  resized.set(5);
  EXPECT_TRUE(direct == algebra);
  EXPECT_TRUE(direct == resized);
}

TEST_F(TestBitset, SetsOfTwoSizesOrWithOneMemberApartAreNotEqual) {
  EXPECT_FALSE(Bitset(64) == Bitset(65));  // both empty
  EXPECT_FALSE(Bitset(0) == Bitset(1));
  EXPECT_FALSE(of(100, {1, 2}) == of(100, {1}));
  EXPECT_FALSE(of(100, {99}) == of(100, {98}));
}

// ---- copies and moves (CST-00052-1)

TEST_F(TestBitset, ACopyIsASetOfItsOwn) {
  Bitset source = of(100, {1});
  Bitset copy = source;
  copy.set(2);
  source.clear(1);
  EXPECT_EQ(members(copy), (std::vector<std::uint32_t>{1, 2}));
  EXPECT_EQ(source.count(), 0u);
}

TEST_F(TestBitset, AMovedSetKeepsItsMembersAndTheSourceIsEmptyAndUsable) {
  Bitset source = of(300, {7, 299});
  Bitset target(std::move(source));
  EXPECT_EQ(members(target), (std::vector<std::uint32_t>{7, 299}));
  EXPECT_EQ(source.size(), 0u);  // NOLINT(bugprone-use-after-move): the moved-from state is what is tested
  EXPECT_EQ(source.count(), 0u);
  source.resize(10);
  source.set(9);
  EXPECT_EQ(members(source), (std::vector<std::uint32_t>{9}));
  Bitset assigned = of(5, {1});
  assigned = std::move(target);
  EXPECT_EQ(assigned.size(), 300u);
  EXPECT_TRUE(target == Bitset(0));  // NOLINT(bugprone-use-after-move)
}

// ---- misuse: refused in a checked build (CST-00057-1; D1/D2: another size is a misuse, an abort)

TEST_F(TestBitset, AnIdAtOrPastTheSizeIsRefusedBySet) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Bitset b(65);
    b.set(65);  // inside the last word: unchecked, it would leave a member past the size
  });
}

TEST_F(TestBitset, AnIdAtOrPastTheSizeIsRefusedByClearAndTest) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Bitset b(65);
    b.clear(100);
  });
  DRIFT_EXPECT_MISUSE_ABORTS({
    const Bitset b(65);
    volatile bool member = b.test(65);
    static_cast<void>(member);
  });
}

TEST_F(TestBitset, AnUnionWithASetOfAnotherSizeIsRefused) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Bitset a(64);
    a.unite(Bitset(65));
  });
}

TEST_F(TestBitset, AnIntersectionOrDifferenceWithASetOfAnotherSizeIsRefused) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Bitset a(10);
    a.intersect(Bitset(9));
  });
  DRIFT_EXPECT_MISUSE_ABORTS({
    Bitset a(10);
    a.subtract(Bitset(0));
  });
}

}  // namespace
