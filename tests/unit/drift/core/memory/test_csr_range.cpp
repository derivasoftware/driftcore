// CsrRange: a node's targets in a Csr, one contiguous range.
#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "drift/core/memory/Csr.hpp"

using drift::core::memory::CsrRange;

TEST(TestCsrRange, ARangeIsItsBoundsAndCountsWhatLiesBetween) {
  const std::uint32_t targets[] = {4, 8, 15};
  const CsrRange all{targets, targets + 3};
  EXPECT_EQ(all.size(), 3u);
  EXPECT_FALSE(all.empty());
  EXPECT_EQ(std::vector<std::uint32_t>(all.begin(), all.end()), (std::vector<std::uint32_t>{4, 8, 15}));
  const CsrRange none{targets + 1, targets + 1};
  EXPECT_TRUE(none.empty());
  EXPECT_EQ(none.size(), 0u);
  EXPECT_TRUE(CsrRange{}.empty());
}
