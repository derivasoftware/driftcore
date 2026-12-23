// Bitset in the uses it is for: which entities are of a kind, which an edit affected, walked in id order.
// One test per verification of design/ds/memory.ds (the Bitset requirements); titles cite MEMORY-TEST-CATALOGUE.md.
// @verifies VER-00615-1
#include <gtest/gtest.h>

#include <cstdint>
#include <set>
#include <utility>
#include <vector>

#include "../../../../unit/drift/core/memory/memory_test_build.hpp"
#include "../../../../unit/drift/core/memory/memory_test_seam.hpp"
#include "drift/core/memory/Bitset.hpp"
#include "drift/core/memory/LimitExceeded.hpp"

using drift::core::memory::Bitset;
using drift::core::memory::LimitExceeded;
using drift::core::memory::testing::Seam;

namespace {

using Ids = std::set<std::uint32_t>;

Bitset of(std::uint32_t size, const Ids& ids) {
  Bitset b(size);
  for (std::uint32_t id : ids) b.set(id);
  return b;
}

std::vector<std::uint32_t> members(const Bitset& b) {
  std::vector<std::uint32_t> m;
  b.forEach([&m](std::uint32_t id) { m.push_back(id); });
  return m;
}

std::vector<std::uint32_t> sorted(const Ids& ids) { return {ids.begin(), ids.end()}; }

const std::vector<std::uint32_t> kSizes = {1, 2, 63, 64, 65, 127, 128, 129, 200, 1000};  // around the word edges

// two sets per size, not a multiple of 64 for most, and what the algebra of them gives
struct Pair {
  Ids left, right;
  explicit Pair(std::uint32_t size) {
    for (std::uint32_t id = 0; id < size; ++id) {
      if (id % 3 == 0) left.insert(id);
      if (id % 5 == 0 || id == size - 1) right.insert(id);
    }
  }
};

}  // namespace

TEST(TestBitsetRuns, EachIdIsSetClearedAndTested) {
  for (std::uint32_t size : kSizes) {
    Bitset b(size);
    Ids naive;
    for (std::uint32_t id : {0u, 63u, 64u, size - 1}) {
      if (id >= size) continue;
      b.set(id);
      naive.insert(id);
    }
    for (std::uint32_t id = 0; id < size; ++id) ASSERT_EQ(b.test(id), naive.count(id) == 1) << size << " " << id;
    b.clear(0);
    naive.erase(0);
    b.clear(size - 1);
    naive.erase(size - 1);
    for (std::uint32_t id = 0; id < size; ++id) ASSERT_EQ(b.test(id), naive.count(id) == 1) << size << " " << id;
  }
}

TEST(TestBitsetRuns, AnIdPastTheSizeStopsInACheckedBuild) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Bitset b(65);
    b.set(65);  // inside the last word: unchecked, it would leave a member past the size (catalogue LM8)
  });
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

// @verifies VER-00616-1
TEST(TestBitsetRuns, TheCountIsTheNumberOfMembers) {
  for (std::uint32_t size : kSizes) {
    Bitset b(size);
    EXPECT_EQ(b.count(), 0u);
    std::uint32_t members = 0;
    for (std::uint32_t id = 0; id < size; id += 1 + id % 7) {
      b.set(id);
      ++members;
    }
    EXPECT_EQ(b.count(), members) << size;
    for (std::uint32_t id = 0; id < size; ++id) b.set(id);
    EXPECT_EQ(b.count(), size) << size;
  }
}

// @verifies VER-00617-1
TEST(TestBitsetRuns, SetsOfOneSizeAreUnited) {
  for (std::uint32_t size : kSizes) {
    const Pair p(size);
    Ids expected = p.left;
    expected.insert(p.right.begin(), p.right.end());
    const Bitset right = of(size, p.right);
    Bitset b = of(size, p.left);
    b.unite(right);
    EXPECT_EQ(members(b), sorted(expected)) << size;
    EXPECT_EQ(members(right), sorted(p.right)) << size;  // the other is never changed
    b.unite(b);  // with itself: unchanged (catalogue AL13)
    EXPECT_EQ(members(b), sorted(expected)) << size;
  }
}

// @verifies VER-00618-1
TEST(TestBitsetRuns, SetsOfOneSizeAreIntersected) {
  for (std::uint32_t size : kSizes) {
    const Pair p(size);
    Ids expected;
    for (std::uint32_t id : p.left)
      if (p.right.count(id)) expected.insert(id);
    Bitset b = of(size, p.left);
    b.intersect(of(size, p.right));
    EXPECT_EQ(members(b), sorted(expected)) << size;
    b.intersect(b);
    EXPECT_EQ(members(b), sorted(expected)) << size;
  }
}

// @verifies VER-00619-1
TEST(TestBitsetRuns, SetsOfOneSizeAreSubtracted) {
  for (std::uint32_t size : kSizes) {
    const Pair p(size);
    Ids expected;
    for (std::uint32_t id : p.left)
      if (!p.right.count(id)) expected.insert(id);
    Bitset b = of(size, p.left);
    b.subtract(of(size, p.right));
    EXPECT_EQ(members(b), sorted(expected)) << size;
    b.subtract(b);  // from itself: empty
    EXPECT_EQ(b.count(), 0u) << size;
    EXPECT_EQ(b.size(), size);
  }
}

// @verifies VER-00620-1
TEST(TestBitsetRuns, TwoSizesStopInACheckedBuild) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Bitset a(64);
    a.unite(Bitset(65));
  });
  DRIFT_EXPECT_MISUSE_ABORTS({
    Bitset a(10);
    a.intersect(Bitset(9));
  });
  DRIFT_EXPECT_MISUSE_ABORTS({
    Bitset a(10);
    a.subtract(Bitset(0));
  });
}

// @verifies VER-00621-1
TEST(TestBitsetRuns, MembersAreVisitedInAscendingOrder) {
  Bitset b(1000);
  for (std::uint32_t id : {999u, 0u, 500u, 64u, 63u, 128u, 1u}) b.set(id);
  EXPECT_EQ(members(b), (std::vector<std::uint32_t>{0, 1, 63, 64, 128, 500, 999}));
  EXPECT_TRUE(members(Bitset(1000)).empty());
  EXPECT_TRUE(members(Bitset(0)).empty());
  Bitset full(130);
  for (std::uint32_t id = 0; id < 130; ++id) full.set(id);
  const std::vector<std::uint32_t> all = members(full);
  ASSERT_EQ(all.size(), 130u);
  for (std::uint32_t id = 0; id < 130; ++id) EXPECT_EQ(all[id], id);
}

// @verifies VER-00622-1
TEST(TestBitsetRuns, ChangingTheSetDuringAVisitStopsInACheckedBuild) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Bitset b(100);
    b.set(3);
    b.set(70);
    b.forEach([&b](std::uint32_t id) { b.clear(id); });  // catalogue AL14: f must not change the set
  });
  DRIFT_EXPECT_MISUSE_ABORTS({
    Bitset b(100);
    b.set(3);
    b.forEach([&b](std::uint32_t) { b.set(90); });
  });
}

// @verifies VER-00623-1
TEST(TestBitsetRuns, AResizeClearsTheSetInPlace) {
  Bitset b = of(1000, {1, 500, 999});
  const std::size_t relocations = b.relocations();
  b.resize(1000);  // its own size
  EXPECT_EQ(b.size(), 1000u);
  EXPECT_EQ(b.count(), 0u);
  b.set(500);
  b.resize(70);  // smaller
  EXPECT_EQ(b.size(), 70u);
  EXPECT_EQ(b.count(), 0u);
  b.resize(1000);  // back to the size it had: nothing grows, nothing comes back
  EXPECT_FALSE(b.test(500));
  EXPECT_EQ(b.relocations(), relocations);
  b.resize(100000);  // larger
  EXPECT_EQ(b.size(), 100000u);
  EXPECT_EQ(b.count(), 0u);
  b.set(99999);
  EXPECT_EQ(members(b), (std::vector<std::uint32_t>{99999}));
}

// @verifies VER-00624-1
TEST(TestBitsetRuns, TheLargestSizesAreCountedWithoutOverflow) {
  DRIFT_REQUIRE_SEAM();
  // the words of a size near 2^32 - 1, read from what the set asks its Column for: the Column's row limit is lowered
  // to one word fewer than the right count, so the request is refused and says how many words it was (catalogue
  // LM7). A word count that wrapped in uint32 would ask for none and not be refused.
  struct Case {
    std::uint32_t bits;
    std::size_t words;
  };
  for (const Case c : {Case{0xFFFFFFFFu, 67108864u}, Case{0xFFFFFFC1u, 67108864u}, Case{0xFFFFFFC0u, 67108863u},
                       Case{0xFFFFFFBFu, 67108863u}}) {
    Seam seam;
    seam.lowerReach("Column", c.words - 1);
    Bitset b = of(65, {64});
    try {
      b.resize(c.bits);
      ADD_FAILURE() << c.bits << " took its words";
    } catch (const LimitExceeded& e) {
      EXPECT_EQ(e.type(), "Column") << c.bits;
      EXPECT_EQ(e.requested(), c.words) << c.bits;
    }
    EXPECT_EQ(b.size(), 65u);  // refused before anything changed
    EXPECT_TRUE(b.test(64));
  }
}

// @verifies VER-00625-1
TEST(TestBitsetRuns, ASizePastTheLimitThrowsLimitExceeded) {
  DRIFT_REQUIRE_SEAM();
  Seam seam;
  seam.lowerReach("Bitset", 100);  // the id limit, lowered (catalogue LM7)
  Bitset b = of(100, {7, 99});  // at the limit
  try {
    b.resize(101);
    ADD_FAILURE() << "a size past the limit was taken";
  } catch (const LimitExceeded& e) {
    EXPECT_EQ(e.type(), "Bitset");
    EXPECT_EQ(e.limit(), 100u);
    EXPECT_EQ(e.requested(), 101u);
  }
  EXPECT_EQ(members(b), (std::vector<std::uint32_t>{7, 99}));  // as it was
  EXPECT_THROW(Bitset{101}, LimitExceeded);
}

// @verifies VER-00626-1
TEST(TestBitsetRuns, SetsWithTheSameSizeAndMembersAreEqual) {
  const Bitset direct = of(200, {5, 64, 199});
  Bitset algebra = of(200, {5, 6, 199});
  algebra.subtract(of(200, {6}));
  algebra.unite(of(200, {64}));
  Bitset resized = of(500, {1, 2, 3});
  resized.resize(200);
  for (std::uint32_t id : {199u, 64u, 5u}) resized.set(id);
  EXPECT_TRUE(direct == algebra);
  EXPECT_TRUE(direct == resized);
  EXPECT_FALSE(direct != algebra);
  EXPECT_TRUE(Bitset(64) != Bitset(65));  // two sizes, both empty
  EXPECT_TRUE(of(100, {1, 2}) != of(100, {1}));
  EXPECT_TRUE(of(100, {99}) != of(100, {98}));
  EXPECT_FALSE(of(100, {99}) == of(100, {98}));
}

// @verifies VER-00627-1
TEST(TestBitsetRuns, AMovedFromSetIsEmptyAndUsable) {
  Bitset source = of(300, {7, 299});
  Bitset target(std::move(source));
  EXPECT_EQ(members(target), (std::vector<std::uint32_t>{7, 299}));
  EXPECT_EQ(source.size(), 0u);  // NOLINT(bugprone-use-after-move): the moved-from state is what is tested
  EXPECT_EQ(source.count(), 0u);
  EXPECT_TRUE(members(source).empty());
  source.resize(10);
  source.set(9);
  EXPECT_EQ(members(source), (std::vector<std::uint32_t>{9}));
  Bitset assigned = of(5, {1});
  assigned = std::move(target);
  EXPECT_EQ(assigned.size(), 300u);
  EXPECT_TRUE(target == Bitset(0));  // NOLINT(bugprone-use-after-move)
  target.resize(64);
  target.set(63);
  EXPECT_EQ(target.count(), 1u);
}
