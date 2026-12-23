// The Column in the uses it is for (DS-728): one field of a table, its rows one after another in one block.
// @verifies VER-00441-2
#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "../../../../unit/drift/core/memory/memory_test_build.hpp"
#include "../../../../unit/drift/core/memory/memory_test_seam.hpp"
#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/LimitExceeded.hpp"

using drift::core::memory::Column;
using drift::core::memory::LimitExceeded;
using drift::core::memory::testing::Seam;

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

// @verifies VER-00442-1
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

// @verifies VER-00592-1
TEST(TestColumnRuns, AReservedColumnFillsToItsReserveWithoutRelocating) {
  Column<std::uint64_t> ids(2);
  ids.reserve(5000);
  const std::size_t relocations = ids.relocations();
  const std::uint64_t* block = ids.data();  // taken after the reserve: valid while the rows fit (catalogue L4)
  for (std::uint64_t i = 0; i < 5000; ++i) ids.push(i * 3);
  EXPECT_EQ(ids.relocations(), relocations);
  EXPECT_EQ(ids.data(), block);
  for (std::uint32_t i = 0; i < 5000; ++i) EXPECT_EQ(block[i], i * 3u);
}

// @verifies VER-00593-1
TEST(TestColumnRuns, ATruncatedColumnKeepsTheRowsBelowTheCut) {
  Column<std::uint32_t> trail;  // a rule engine's trail of bindings, undone to a mark
  for (std::uint32_t i = 0; i < 400; ++i) trail.push(i);
  const std::size_t capacity = trail.capacityRows();
  const std::size_t relocations = trail.relocations();
  for (std::uint32_t cut : {300u, 120u, 1u, 0u}) {
    trail.truncate(cut);
    ASSERT_EQ(trail.size(), cut);
    for (std::uint32_t i = 0; i < cut; ++i) ASSERT_EQ(trail[i], i);
  }
  for (std::uint32_t i = 0; i < 400; ++i) trail.push(1000 + i);  // grows again in the same block
  EXPECT_EQ(trail[399], 1399u);
  EXPECT_EQ(trail.capacityRows(), capacity);
  EXPECT_EQ(trail.relocations(), relocations);
}

// @verifies VER-00593-1
TEST(TestColumnRuns, ATruncatePastTheSizeStopsInACheckedBuild) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Column<std::uint32_t> c;
    c.append(10, 1u);
    c.truncate(11);
  });
}

// @verifies VER-00594-1
TEST(TestColumnRuns, ARowPastTheSizeStopsInACheckedBuild) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Column<std::uint32_t> c(64);
    c.append(10, 1u);
    c.truncate(4);
    volatile std::uint32_t read = c[7];  // a row the truncate cut, inside the block
    static_cast<void>(read);
  });
  DRIFT_EXPECT_MISUSE_ABORTS({
    const Column<std::uint32_t> c(64);
    volatile std::uint32_t read = c[0];  // past the end of an empty column
    static_cast<void>(read);
  });
}

// @verifies VER-00595-1
TEST(TestColumnRuns, AnAppendFromAPartlyOverlappingRangeStopsInACheckedBuild) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Column<std::uint32_t> c(64);
    c.append(10, 1u);
    c.append(c.data() + 8, 4);  // rows 8 and 9, then two the column does not hold
  });
}

// @verifies VER-00595-1
TEST(TestColumnRuns, AnAppendFromTheSpareRoomStopsInACheckedBuild) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Column<std::uint32_t> c(64);
    c.append(10, 1u);
    c.append(c.data() + 20, 2);  // inside the block, past the rows: bytes the next relocation leaves behind
  });
}

// @verifies VER-00596-1
TEST(TestColumnRuns, RowsPastTheLimitThrowLimitExceeded) {
  // a count whose bytes wrap size_t: refused in every build, before anything is taken
  Column<std::uint64_t> wide;
  const std::size_t wraps = std::numeric_limits<std::size_t>::max() / sizeof(std::uint64_t) + 2;
  EXPECT_THROW(wide.append(wraps, 0), LimitExceeded);
  EXPECT_THROW(wide.reserve(wraps), LimitExceeded);
  EXPECT_THROW(Column<std::uint64_t>{wraps}, LimitExceeded);
  EXPECT_TRUE(wide.empty());
  // more rows than size_t can count above those held: the request named is the count asked, not a wrapped sum
  Column<std::uint8_t> held;
  held.append(10, 1);
  const std::size_t huge = std::numeric_limits<std::size_t>::max() - 5;
  try {
    held.append(huge, 0);
    ADD_FAILURE() << "a count past size_t above the rows held was taken";
  } catch (const LimitExceeded& e) {
    EXPECT_EQ(e.type(), "Column");
    EXPECT_EQ(e.requested(), huge);
  }
  EXPECT_EQ(held.size(), 10u);

  DRIFT_REQUIRE_SEAM();
  Seam seam;
  seam.lowerReach("Column", 100);  // the row limit, lowered so a test reaches it without gigabytes
  Column<std::uint32_t> c(8);
  c.append(99, 7u);
  EXPECT_EQ(c.push(8), 99u);  // the last row the limit allows
  try {
    c.push(9);
    ADD_FAILURE() << "a row past the limit was taken";
  } catch (const LimitExceeded& e) {
    EXPECT_EQ(e.type(), "Column");
    EXPECT_EQ(e.limit(), 100u);
    EXPECT_EQ(e.requested(), 101u);
  }
  EXPECT_THROW(c.append(5, 1u), LimitExceeded);
  const std::uint32_t outside[] = {1, 2};
  EXPECT_THROW(c.append(outside, 2), LimitExceeded);
  EXPECT_EQ(c.size(), 100u);  // as it was
  EXPECT_EQ(c[99], 8u);
  EXPECT_THROW(Column<std::uint32_t>{101}, LimitExceeded);  // an estimate past the limit
  EXPECT_NO_THROW(Column<std::uint32_t>{100});
  c.truncate(50);
  EXPECT_EQ(c.append(50, 3u), 50u);  // room again below the limit
}

// @verifies VER-00597-1
TEST(TestColumnRuns, AMovedFromColumnIsEmptyAndUsable) {
  Column<std::uint32_t> source;
  source.append(300, 9u);
  const std::uint32_t* block = source.data();
  Column<std::uint32_t> target(std::move(source));
  EXPECT_EQ(target.data(), block);  // the block moves with the column: pointers stay valid in the target
  EXPECT_EQ(target.size(), 300u);
  EXPECT_TRUE(source.empty());  // NOLINT(bugprone-use-after-move): the moved-from state is what is tested
  EXPECT_EQ(source.size(), 0u);
  const std::uint32_t outside[] = {4, 5, 6};
  EXPECT_EQ(source.append(outside, 3), 0u);  // a column with no block takes rows from outside
  EXPECT_EQ(source.push(7), 3u);
  EXPECT_EQ(source.append(2, 8u), 4u);
  EXPECT_EQ(std::vector<std::uint32_t>(source.data(), source.data() + source.size()),
            (std::vector<std::uint32_t>{4, 5, 6, 7, 8, 8}));

  Column<std::uint32_t> assigned;
  assigned.append(5, 1u);
  assigned = std::move(target);
  EXPECT_EQ(assigned.size(), 300u);
  EXPECT_TRUE(target.empty());  // NOLINT(bugprone-use-after-move)
  target.reserve(10);
  target.truncate(0);
  target.reset();
  EXPECT_EQ(target.push(1), 0u);

  Column<std::uint32_t> fresh;
  Column<std::uint32_t> emptied(std::move(fresh));
  EXPECT_EQ(fresh.append(static_cast<const std::uint32_t*>(nullptr), 0), 0u);  // NOLINT(bugprone-use-after-move)
}
