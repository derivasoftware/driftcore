// The Region in the uses it is for (DS-708, DS-709): one test per capability its requirements and constraints name.
#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/memory/Region.hpp"
#include "drift/core/memory/Rewind.hpp"

using namespace drift::core::memory;

namespace {
struct Row {  // plain data: ids and offsets, no pointer, no string
  std::uint32_t id;
  std::uint32_t kind;
  Offset<std::uint32_t> targets;
  std::uint32_t count;
};
}  // namespace

TEST(TestRegionRuns, OffsetsNameTheSameValuesAfterTheRegionGrowsAndMoves) {
  Region region(128);
  std::vector<Offset<Row>> rows;
  for (std::uint32_t i = 0; i < 500; ++i) {
    const Offset<Row> row = region.allocate<Row>();
    const Offset<std::uint32_t> targets = region.allocate<std::uint32_t>(2);
    *region.at(row) = Row{i, i % 7, targets, 2};
    region.at(targets)[0] = i;
    region.at(targets)[1] = i + 1;
    rows.push_back(row);
  }
  EXPECT_GE(region.relocations(), 1u);
  for (std::uint32_t i = 0; i < 500; ++i) {
    const Row& row = *region.at(rows[i]);
    EXPECT_EQ(row.id, i);
    EXPECT_EQ(region.at(row.targets)[1], i + 1);
  }
  const Region moved = [&] { return std::move(region); }();  // one block: moved as is
  EXPECT_EQ(moved.at(rows[499])->id, 499u);
}

TEST(TestRegionRuns, ARegionTakesItsEstimateFirstAndGrowsOnlyWhenAnAllocationDoesNotFit) {
  Region region(4096);
  EXPECT_EQ(region.capacity(), 4096u);
  region.allocate<std::uint64_t>(512);  // exactly the estimate
  EXPECT_EQ(region.relocations(), 0u);
  region.allocate<std::uint64_t>();  // one more does not fit
  EXPECT_EQ(region.relocations(), 1u);
  EXPECT_GT(region.capacity(), 4096u);
}

TEST(TestRegionRuns, EachPlaceIsAlignedForItsType) {
  Region region(256);
  region.allocate<char>(3);
  EXPECT_EQ(region.allocate<std::uint64_t>().bytes % alignof(std::uint64_t), 0u);
  region.allocate<char>();
  EXPECT_EQ(region.allocate<std::uint32_t>().bytes % alignof(std::uint32_t), 0u);
  region.allocate<char>();
  EXPECT_EQ(region.allocate<double>(4).bytes % alignof(double), 0u);
}

TEST(TestRegionRuns, ARewindToAMarkGivesBackEveryPlaceHandedOutAfterIt) {
  Region region(256);
  region.allocate<std::uint32_t>(2);
  const std::uint32_t mark = region.mark();
  const std::uint32_t first = region.allocate<std::uint32_t>(16).bytes;
  region.allocate<std::uint64_t>(4);
  region.rewind(mark);
  EXPECT_EQ(region.used(), mark);
  EXPECT_EQ(region.allocate<std::uint32_t>(16).bytes, first);  // the same place is handed out again
}

TEST(TestRegionRuns, ARewindToAMarkBeyondWhatWasHandedOutIsRejected) {
  Region region(256);
  region.allocate<std::uint32_t>(4);
  EXPECT_THROW(region.rewind(region.used() + 8), std::logic_error);
  EXPECT_EQ(region.used(), 16u);  // and nothing moved
}

TEST(TestRegionRuns, AResetRegionKeepsItsBlockForTheNextRun) {
  Region region(64);
  region.allocate<std::uint64_t>(1000);
  const std::size_t capacity = region.capacity();
  const std::size_t relocations = region.relocations();
  region.reset();
  EXPECT_EQ(region.used(), 0u);
  EXPECT_EQ(region.capacity(), capacity);
  region.allocate<std::uint64_t>(1000);  // the second run fits in the kept block
  EXPECT_EQ(region.relocations(), relocations);
}

TEST(TestRegionRuns, TheHighWaterSizesTheNextRunSoItNeverGrows) {
  Region region(64);
  region.allocate<std::uint64_t>(1000);
  region.rewind(0);
  region.allocate<std::uint64_t>(10);
  EXPECT_EQ(region.highWater(), 1000u * sizeof(std::uint64_t));  // the most it held, not what it holds
  Region next(region.highWater());
  next.allocate<std::uint64_t>(1000);
  EXPECT_EQ(next.relocations(), 0u);
}

TEST(TestRegionRuns, ARegionHoldsOnlyPlainDataAlignedAtMostAsMaxAlign) {
  static_assert(Region::holds<Row>(), "ids and offsets are plain data");
  static_assert(Region::holds<std::uint64_t>(), "integers are plain data");
  static_assert(!Region::holds<std::string>(), "a string owns memory elsewhere");
  static_assert(!Region::holds<std::vector<int>>(), "a vector owns memory elsewhere");
  struct alignas(2 * alignof(std::max_align_t)) Wide {
    char c;
  };
  static_assert(!Region::holds<Wide>(), "the block aligns up to max_align_t only");
  SUCCEED();  // the checks above are the compiler's; allocate<T> refuses what holds<T> refuses
}

TEST(TestRegionRuns, ARegionSpansAtMostTheReachOfA32BitOffset) {
  Region region(64);
  const std::size_t fourGiB = std::size_t{1} << 32;
  EXPECT_THROW(region.allocate<char>(fourGiB), std::length_error);
  EXPECT_EQ(region.used(), 0u);  // refused before taking any memory
  EXPECT_EQ(region.capacity(), 64u);
}

TEST(TestRegionRuns, AScopedRewindReturnsTheRegionToItsMarkWhenTheScopeEnds) {
  Region region(256);
  region.allocate<std::uint32_t>(3);
  const std::uint32_t before = region.mark();
  {
    RegionRewind step(region);
    region.allocate<std::uint32_t>(50);
    EXPECT_GT(region.used(), before);
  }
  EXPECT_EQ(region.used(), before);
}

TEST(TestRegionRuns, ACopyHoldsTheSameValuesAtTheSameOffsetsInABlockOfItsOwn) {
  Region region(128);
  std::vector<Offset<Row>> rows;
  for (std::uint32_t i = 0; i < 50; ++i) {
    rows.push_back(region.allocate<Row>());
    *region.at(rows.back()) = Row{i, i % 3, Offset<std::uint32_t>{}, 0};
  }
  Region snapshot(region);  // a snapshot: the bytes are the values
  for (std::uint32_t i = 0; i < 50; ++i) region.at(rows[i])->id = 1000 + i;  // the original moves on
  for (std::uint32_t i = 0; i < 50; ++i) EXPECT_EQ(snapshot.at(rows[i])->id, i);
  EXPECT_EQ(snapshot.used(), region.used());
  EXPECT_NE(snapshot.data(), region.data());
  Region assigned(16);
  assigned = snapshot;
  EXPECT_EQ(assigned.at(rows[49])->kind, 49u % 3);
}
