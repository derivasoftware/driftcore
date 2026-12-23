// Region: one contiguous block of plain data addressed by offsets (DS-708).
#include <gtest/gtest.h>

#include <cstdint>

#include "drift/core/memory/LimitExceeded.hpp"
#include "drift/core/memory/Region.hpp"
#include "memory_test_seam.hpp"

using drift::core::memory::Offset;
using drift::core::memory::LimitExceeded;
using drift::core::memory::Region;
using drift::core::memory::testing::Seam;

TEST(TestRegion, AnAllocationIsAlignedForItsType) {
  Region region(64);
  region.allocate<char>(3);
  const Offset<std::uint64_t> at = region.allocate<std::uint64_t>();
  EXPECT_EQ(at.bytes % alignof(std::uint64_t), 0u);
  EXPECT_EQ(region.used(), at.bytes + sizeof(std::uint64_t));
}

TEST(TestRegion, OffsetsSurviveGrowthByRelocation) {
  Region region(64);
  const Offset<std::uint32_t> first = region.allocate<std::uint32_t>(4);
  for (int i = 0; i < 4; ++i) region.at(first)[i] = 100u + static_cast<std::uint32_t>(i);
  region.allocate<std::uint32_t>(1000);  // past the first block: the region moves to a larger one
  EXPECT_GE(region.relocations(), 1u);
  EXPECT_GE(region.capacity(), 4004u * sizeof(std::uint32_t) / 4);
  for (int i = 0; i < 4; ++i) EXPECT_EQ(region.at(first)[i], 100u + static_cast<std::uint32_t>(i));
}

TEST(TestRegion, RewindUndoesWhatCameAfterTheMark) {
  Region region(256);
  region.allocate<std::uint32_t>(2);
  const std::uint32_t mark = region.mark();
  region.allocate<std::uint32_t>(10);
  region.rewind(mark);
  EXPECT_EQ(region.used(), mark);
  EXPECT_EQ(region.allocate<std::uint32_t>().bytes, mark);  // the same place is handed out again
}

TEST(TestRegion, ResetEmptiesItAndKeepsTheBlockAndItsHighWater) {
  Region region(64);
  region.allocate<std::uint64_t>(100);
  const std::size_t capacity = region.capacity();
  const std::size_t high = region.highWater();
  region.reset();
  EXPECT_EQ(region.used(), 0u);
  EXPECT_EQ(region.capacity(), capacity);
  EXPECT_EQ(region.highWater(), high);
}

TEST(TestRegion, RewindingAheadOfWhereItIsIsAMisuse) {
  // REQ-00352-3: a misuse aborts in a checked build and is unchecked in Release (design v2.2)
#if defined(DRIFT_MEMORY_CHECKS)
  Region region(64);
  region.allocate<char>(4);
  EXPECT_DEATH(region.rewind(8), "Region::rewind");
#else
  GTEST_SKIP() << "a misuse is checked only when DRIFT_MEMORY_CHECKS is on";
#endif
}

TEST(TestRegion, ACopyHoldsTheSameValuesInABlockOfItsOwn) {
  Region region(64);
  const Offset<std::uint32_t> at = region.allocate<std::uint32_t>(3);
  region.at(at)[2] = 42;
  Region copy(region);
  region.at(at)[2] = 7;
  EXPECT_EQ(copy.at(at)[2], 42u);
  EXPECT_EQ(copy.used(), region.used());
  Region assigned(8);
  assigned = copy;
  EXPECT_EQ(assigned.at(at)[2], 42u);
}

TEST(TestRegion, AReservePastTheReachThrowsLimitExceededAndAReserveWithinItKeepsTheUse) {
  Region region(64);
  region.allocate<std::uint32_t>(4);
  EXPECT_THROW(region.reserve(std::size_t{1} << 33), drift::core::memory::LimitExceeded);
  region.reserve(4096);
  EXPECT_GE(region.capacity(), 4096u);
  EXPECT_EQ(region.used(), 16u);
  EXPECT_EQ(region.highWater(), 16u);  // a reserve is no use
}

// DS-1056: a place is taken in the block, inline, only while the block is within the reach; a block grown before the
// reach was lowered has room past it, and a place there is still refused, the region as it was
TEST(TestRegion, ABlockWithRoomPastALoweredReachStillHoldsToTheReach) {
  DRIFT_REQUIRE_SEAM();
  Seam seam;
  Region region(256);
  region.allocate<char>(10);
  ASSERT_GE(region.capacity(), 256u);
  seam.lowerReach("Region", 100);
  EXPECT_EQ(region.allocate<char>(10).bytes, 10u);  // within the reach: taken, in the block as it was
  const std::size_t used = region.used();
  const std::byte* data = region.data();
  EXPECT_THROW(region.allocate<char>(85), LimitExceeded);  // room in the block, past the reach
  EXPECT_EQ(region.used(), used);
  EXPECT_EQ(region.data(), data);
}

// DS-1056: an alignment can put a place's start past the block's end, which is no room in the block
TEST(TestRegion, AnAlignedStartPastTheBlockIsNoRoomInIt) {
  DRIFT_REQUIRE_SEAM();
  Seam seam;
  seam.lowerReach("Region", 100);
  Region region(64);
  region.allocate<char>(99);
  ASSERT_EQ(region.capacity(), 100u);  // grown to the reach, which is no multiple of 8
  EXPECT_THROW(region.allocate<std::uint64_t>(), LimitExceeded);  // it would start at 104
  EXPECT_EQ(region.used(), 99u);
}
