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

TEST(TestColumnRuns, ARowOfTheColumnItselfIsPushedAndAppendedEvenWhenTheBlockMoves) {
  // each call below is made with the column's block exactly full (filled to its capacity first), so it relocates and frees the block its argument
  // points into: the argument must be read before that (DS-739, found in review of DS-728)
  Column<std::uint64_t> pushed(4);
  for (std::uint64_t i = 0; pushed.size() < pushed.capacityRows(); ++i) pushed.push(100 + i);
  ASSERT_EQ(pushed.size(), pushed.capacityRows());
  const std::uint32_t p = pushed.push(pushed[1]);
  EXPECT_EQ(pushed[p], 101u);

  Column<std::uint64_t> filled(4);
  for (std::uint64_t i = 0; filled.size() < filled.capacityRows(); ++i) filled.push(200 + i);
  ASSERT_EQ(filled.size(), filled.capacityRows());
  const std::uint32_t f = filled.append(3, filled[2]);
  EXPECT_EQ(filled[f], 202u);
  EXPECT_EQ(filled[f + 2], 202u);

  Column<std::uint64_t> copied(4);
  for (std::uint64_t i = 0; copied.size() < copied.capacityRows(); ++i) copied.push(300 + i);
  ASSERT_EQ(copied.size(), copied.capacityRows());
  const std::uint32_t c = copied.append(copied.data() + 1, 3);  // its own rows 1..3, appended
  EXPECT_EQ(copied[c], 301u);
  EXPECT_EQ(copied[c + 2], 303u);
  EXPECT_GE(pushed.relocations() + filled.relocations() + copied.relocations(), 3u);
}
