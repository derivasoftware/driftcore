// RegionRewind: the scoped mark of a Region (DS-708).
#include <gtest/gtest.h>

#include <cstdint>

#include "drift/core/memory/Region.hpp"
#include "drift/core/memory/Rewind.hpp"

using drift::core::memory::Region;
using drift::core::memory::RegionRewind;

TEST(TestRegionRewind, ARegionIsBackWhereItWasWhenTheScopeEnds) {
  Region region(256);
  region.allocate<std::uint32_t>(3);
  const std::uint32_t before = region.mark();
  {
    RegionRewind step(region);
    region.allocate<std::uint32_t>(50);
  }
  EXPECT_EQ(region.used(), before);
}
