// BlockSource: where every block of the memory module comes from, each kind's limit, Strings' hash, the tests' seam.
#include <gtest/gtest.h>

#include <cstdint>
#include <new>

#include "drift/core/memory/BlockSource.hpp"
#include "memory_test_build.hpp"
#include "memory_test_seam.hpp"

using drift::core::memory::BlockSource;
using drift::core::memory::kBlockAlignment;
using drift::core::memory::Reach;
using drift::core::memory::testing::Seam;

TEST(TestBlockSource, ABlockIsZeroFilledAndAlignedToACacheLine) {
  for (std::size_t bytes : {std::size_t{1}, std::size_t{63}, std::size_t{64}, std::size_t{4097}}) {
    std::byte* block = BlockSource::take(bytes);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(block) % kBlockAlignment, 0u) << bytes;
    for (std::size_t i = 0; i < bytes; ++i) EXPECT_EQ(block[i], std::byte{0}) << bytes << " " << i;
    BlockSource::give(block, bytes);
  }
  BlockSource::give(nullptr, 0);  // nothing to give
  EXPECT_EQ(BlockSource::kAlignment, kBlockAlignment);
}

TEST(TestBlockSource, EachKindHasItsLimit) {
  EXPECT_EQ(BlockSource::reach(Reach::RegionBytes), 0xFFFFFFFFu);
  EXPECT_EQ(BlockSource::reach(Reach::ColumnRows), 0xFFFFFFFFu);
  EXPECT_EQ(BlockSource::reach(Reach::StringsNames), std::size_t{1} << 30);
  EXPECT_EQ(BlockSource::reach(Reach::StringsBytes), 0xFFFFFFFFu);
  EXPECT_EQ(BlockSource::reach(Reach::CsrNodes), 0xFFFFFFFEu);
  EXPECT_EQ(BlockSource::reach(Reach::BitsetIds), 0xFFFFFFFFu);
  EXPECT_EQ(BlockSource::hashed(12345u), 12345u);  // no hash forced
}

TEST(TestBlockSource, TheSeamFailsATakeLowersALimitForcesAHashAndRestores) {
  DRIFT_REQUIRE_SEAM();
  {
    Seam seam;
    const std::size_t before = BlockSource::taken();
    BlockSource::failAt(2);
    std::byte* first = BlockSource::take(64);
    EXPECT_THROW(BlockSource::take(64), std::bad_alloc);
    EXPECT_EQ(BlockSource::taken(), before + 2);
    BlockSource::give(first, 64);
    BlockSource::lowerReach("Region", 1000);
    BlockSource::lowerReach("Bitset", 7);  // the last kind's name
    EXPECT_EQ(BlockSource::reach(Reach::RegionBytes), 1000u);
    EXPECT_EQ(BlockSource::reach(Reach::BitsetIds), 7u);
    BlockSource::forceHash(99u);
    EXPECT_EQ(BlockSource::hashed(12345u), 99u);
  }  // the Seam restores
  EXPECT_EQ(BlockSource::reach(Reach::RegionBytes), 0xFFFFFFFFu);
  EXPECT_EQ(BlockSource::reach(Reach::BitsetIds), 0xFFFFFFFFu);
  EXPECT_EQ(BlockSource::hashed(12345u), 12345u);
  std::byte* again = BlockSource::take(64);  // no failure left
  BlockSource::give(again, 64);
}

TEST(TestBlockSource, LoweringTheLimitOfAnUnknownTypeIsAMisuse) {
  DRIFT_REQUIRE_SEAM();
  DRIFT_EXPECT_MISUSE_ABORTS(BlockSource::lowerReach("Regions", 10));
}

TEST(TestBlockSource, APlacementPutsEveryBlockThatFarPastA4KiBBoundaryAndRestoreTakesItBack) {
  DRIFT_REQUIRE_SEAM();
  Seam seam;
  seam.placeAt(192);
  std::byte* placed = BlockSource::take(100);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(placed) % 4096, 192u);
  EXPECT_EQ(placed[99], std::byte{0});  // zero-filled, every byte its own (ASan)
  BlockSource::give(placed, 100);       // found back from its boundary (ASan: no leak, no bad free)
  BlockSource::restore();
  std::byte* plain = BlockSource::take(64);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(plain) % 4096, 0u);
  BlockSource::give(plain, 64);
}

TEST(TestBlockSource, APlacementOffTheBlockAlignmentOrPastTheBoundaryIsAMisuse) {
  DRIFT_REQUIRE_SEAM();
  DRIFT_EXPECT_MISUSE_ABORTS(BlockSource::placeAt(32));
  DRIFT_EXPECT_MISUSE_ABORTS(BlockSource::placeAt(4096));
}

TEST(TestBlockSource, OutsideATestingBuildTheSeamDoesNothing) {
  if (DRIFT_TEST_SEAM) GTEST_SKIP() << "the seam acts in this build";
  BlockSource::failAt(1);
  std::byte* block = BlockSource::take(64);  // does not fail
  BlockSource::give(block, 64);
  BlockSource::lowerReach("Region", 10);
  EXPECT_EQ(BlockSource::reach(Reach::RegionBytes), 0xFFFFFFFFu);
  BlockSource::forceHash(1u);
  EXPECT_EQ(BlockSource::hashed(5u), 5u);
  EXPECT_EQ(BlockSource::taken(), 0u);
  BlockSource::placeAt(64);
  std::byte* unplaced = BlockSource::take(64);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(unplaced) % kBlockAlignment, 0u);
  BlockSource::give(unplaced, 64);
  BlockSource::restore();
}
