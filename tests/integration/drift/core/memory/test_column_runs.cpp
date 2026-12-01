// The Column in the uses it is for (DS-728): one field of a table, its rows one after another in one block.
#include <gtest/gtest.h>

#include <cstdint>
#include <string>

#include "drift/core/memory/Column.hpp"

using drift::core::memory::Column;

TEST(TestColumnRuns, AColumnHoldsAFieldsRowsInOneBlockEachNamedByItsIndex) {
  Column<std::uint32_t> kind(4), parent(4);  // a table as a structure of arrays: one Column per field
  for (std::uint32_t e = 0; e < 1000; ++e) {
    EXPECT_EQ(kind.push(e % 5), e);  // a row is its index
    parent.push(e / 10);
  }
  const std::uint32_t extra[] = {7, 8, 9};
  EXPECT_EQ(kind.append(extra, 3), 1000u);
  EXPECT_EQ(kind.append(2, 4u), 1003u);
  EXPECT_GE(kind.relocations(), 1u);  // it grew, and every row kept its index and value
  const std::uint32_t* rows = kind.data();
  for (std::uint32_t e = 0; e < 1000; ++e) {
    EXPECT_EQ(rows[e], e % 5);  // contiguous: one pointer walks the whole field
    EXPECT_EQ(parent[e], e / 10);
  }
  EXPECT_EQ(kind[1002], 9u);
  EXPECT_EQ(kind[1004], 4u);
  EXPECT_EQ(kind.size(), 1005u);
}

TEST(TestColumnRuns, AResetColumnIsRefilledByTheNextReloadWithoutGrowing) {
  Column<std::uint64_t> names(1);
  for (std::uint64_t i = 0; i < 4096; ++i) names.push(i);
  const std::size_t grown = names.relocations();
  const std::size_t capacity = names.capacityRows();
  names.reset();
  EXPECT_TRUE(names.empty());
  EXPECT_EQ(names.capacityRows(), capacity);
  for (std::uint64_t i = 0; i < 4096; ++i) names.push(i * 2);  // the next reload, the same size
  EXPECT_EQ(names.relocations(), grown);
  EXPECT_EQ(names.highWaterRows(), 4096u);
  EXPECT_EQ(names[4095], 8190u);
}
