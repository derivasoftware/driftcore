// Column: one contiguous column of plain rows (STORE PoC).
#include <gtest/gtest.h>

#include <cstdint>

#include "drift/core/memory/Column.hpp"

using drift::core::memory::Column;

TEST(TestColumn, RowsAreIndicesThatSurviveGrowth) {
  Column<std::uint32_t> c(4);
  for (std::uint32_t i = 0; i < 1000; ++i) EXPECT_EQ(c.push(i * 3), i);
  EXPECT_GE(c.relocations(), 1u);
  for (std::uint32_t i = 0; i < 1000; ++i) EXPECT_EQ(c[i], i * 3);
}

TEST(TestColumn, AppendFillsOrCopiesContiguousRows) {
  Column<std::uint32_t> c;
  EXPECT_EQ(c.append(3, 7u), 0u);
  const std::uint32_t more[] = {1, 2};
  EXPECT_EQ(c.append(more, 2), 3u);
  EXPECT_EQ(c.size(), 5u);
  EXPECT_EQ(c[2], 7u);
  EXPECT_EQ(c.data()[4], 2u);
}

TEST(TestColumn, ResetKeepsTheBlockSoTheNextFillDoesNotGrow) {
  Column<std::uint64_t> c(1);
  for (std::uint64_t i = 0; i < 5000; ++i) c.push(i);
  const std::size_t relocations = c.relocations();
  c.reset();
  EXPECT_TRUE(c.empty());
  for (std::uint64_t i = 0; i < 5000; ++i) c.push(i);
  EXPECT_EQ(c.relocations(), relocations);
  EXPECT_EQ(c.highWaterRows(), 5000u);
}
