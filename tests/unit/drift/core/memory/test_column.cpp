// Column<T>: one field of a table, plain rows one after another in a Region of its own; a row is its index.
// Unit tests per function and per invariant (MEMORY-TEST-CATALOGUE.md: lifetimes L1/L2/L4, aliasing AL1-AL3, limits
// LM1/LM6, construction C1, moves L17/L18), written against w2:p3's design (design/ds/memory.ds) and the Owner's
// decisions of 2026-12-01: a misuse aborts in a checked build, a limit throws LimitExceeded.
#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <limits>
#include <utility>
#include <vector>

#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/LimitExceeded.hpp"
#include "memory_test_build.hpp"

using drift::core::memory::Column;
using drift::core::memory::LimitExceeded;

namespace {

class TestColumn : public ::testing::Test {
 protected:
  // a column filled to exactly its capacity, so the next row it takes relocates the block
  static Column<std::uint32_t> full(std::size_t estimate) {
    Column<std::uint32_t> c(estimate);
    while (c.size() < c.capacityRows()) c.push(c.size() * 7u + 1u);
    return c;
  }
  static std::vector<std::uint32_t> rows(const Column<std::uint32_t>& c) {
    return std::vector<std::uint32_t>(c.data(), c.data() + c.size());
  }
};

// ---- rows, growth and the block (REQ-00381-1, REQ-00382-1)

TEST_F(TestColumn, RowsAreIndicesThatSurviveGrowth) {
  Column<std::uint32_t> c(4);
  for (std::uint32_t i = 0; i < 1000; ++i) EXPECT_EQ(c.push(i * 3), i);
  EXPECT_GE(c.relocations(), 1u);
  for (std::uint32_t i = 0; i < 1000; ++i) EXPECT_EQ(c[i], i * 3);
}

TEST_F(TestColumn, AppendFillsOrCopiesContiguousRows) {
  Column<std::uint32_t> c;
  EXPECT_EQ(c.append(3, 7u), 0u);
  const std::uint32_t more[] = {1, 2};
  EXPECT_EQ(c.append(more, 2), 3u);
  EXPECT_EQ(c.size(), 5u);
  EXPECT_EQ(c[2], 7u);
  EXPECT_EQ(c.data()[4], 2u);
}

TEST_F(TestColumn, AppendOfNoRowsAnswersTheSizeAndChangesNothing) {
  Column<std::uint32_t> c;
  c.push(5);
  const std::size_t relocations = c.relocations();
  EXPECT_EQ(c.append(0, 9u), 1u);
  EXPECT_EQ(c.append(static_cast<const std::uint32_t*>(nullptr), 0), 1u);  // no rows: the pointer is never read
  EXPECT_EQ(c.size(), 1u);
  EXPECT_EQ(c.relocations(), relocations);
}

TEST_F(TestColumn, AZeroEstimateStillTakesRows) {
  Column<std::uint64_t> c(0);
  EXPECT_TRUE(c.empty());
  EXPECT_GE(c.capacityRows(), 1u);
  EXPECT_EQ(c.push(42), 0u);
  EXPECT_EQ(c[0], 42u);
}

TEST_F(TestColumn, ResetKeepsTheBlockSoTheNextFillDoesNotGrow) {
  Column<std::uint64_t> c(1);
  for (std::uint64_t i = 0; i < 5000; ++i) c.push(i);
  const std::size_t relocations = c.relocations();
  const std::size_t capacity = c.capacityRows();
  c.reset();
  EXPECT_TRUE(c.empty());
  EXPECT_EQ(c.capacityRows(), capacity);
  for (std::uint64_t i = 0; i < 5000; ++i) c.push(i);
  EXPECT_EQ(c.relocations(), relocations);
  EXPECT_EQ(c.highWaterRows(), 5000u);
}

TEST_F(TestColumn, TheHighWaterIsTheMostRowsItHeldThroughTruncatesAndResets) {
  Column<std::uint32_t> c;
  c.append(300, 1u);
  c.truncate(10);
  c.reset();
  c.append(20, 2u);
  EXPECT_EQ(c.highWaterRows(), 300u);
}

TEST_F(TestColumn, TheBlockIsAlignedToACacheLineForEveryRowType) {  // D3: 64-byte blocks
  Column<std::uint8_t> bytes(3);
  Column<std::uint16_t> halves(5);
  Column<double> doubles(7);
  for (int i = 0; i < 2000; ++i) {
    bytes.push(1);
    halves.push(2);
    doubles.push(3.0);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(bytes.data()) % 64, 0u);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(halves.data()) % 64, 0u);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(doubles.data()) % 64, 0u);
  }
}

// ---- reserve (REQ-00530-1)

TEST_F(TestColumn, AReserveGrowsOnceAndRowsUpToItNeverRelocate) {
  Column<std::uint32_t> c(4);
  const std::size_t before = c.relocations();
  c.reserve(10000);
  EXPECT_LE(c.relocations(), before + 1);
  EXPECT_GE(c.capacityRows(), 10000u);
  const std::size_t reserved = c.relocations();
  const std::uint32_t* block = c.data();
  for (std::uint32_t i = 0; i < 10000; ++i) c.push(i);
  EXPECT_EQ(c.relocations(), reserved);
  EXPECT_EQ(c.data(), block);  // a pointer taken after the last growth stays valid while rows fit (L4)
}

TEST_F(TestColumn, AReserveWithinTheCapacityGrowsNothing) {
  Column<std::uint32_t> c(64);
  c.append(10, 1u);
  const std::size_t relocations = c.relocations();
  const std::uint32_t* block = c.data();
  c.reserve(0);
  c.reserve(5);
  c.reserve(c.capacityRows());
  EXPECT_EQ(c.relocations(), relocations);
  EXPECT_EQ(c.data(), block);
  EXPECT_EQ(c.size(), 10u);
}

TEST_F(TestColumn, AReserveKeepsEveryRow) {
  Column<std::uint32_t> c = full(16);
  const std::vector<std::uint32_t> before = rows(c);
  c.reserve(c.capacityRows() * 5);
  EXPECT_EQ(rows(c), before);
}

// ---- truncate (REQ-00531-1)

TEST_F(TestColumn, ATruncateKeepsTheRowsBelowTheCutTheBlockAndPointersBelowIt) {
  Column<std::uint32_t> c;
  for (std::uint32_t i = 0; i < 100; ++i) c.push(i);
  const std::size_t capacity = c.capacityRows();
  const std::size_t relocations = c.relocations();
  const std::uint32_t* row10 = &c[10];
  c.truncate(40);
  EXPECT_EQ(c.size(), 40u);
  EXPECT_EQ(c.capacityRows(), capacity);
  EXPECT_EQ(c.relocations(), relocations);
  EXPECT_EQ(&c[10], row10);
  EXPECT_EQ(*row10, 10u);
  for (std::uint32_t i = 0; i < 40; ++i) EXPECT_EQ(c[i], i);
}

TEST_F(TestColumn, ATruncateToTheSizeChangesNothingAndToZeroEmpties) {
  Column<std::uint32_t> c;
  c.append(30, 4u);
  c.truncate(30);
  EXPECT_EQ(c.size(), 30u);
  c.truncate(0);
  EXPECT_TRUE(c.empty());
}

TEST_F(TestColumn, RowsTakenAfterATruncateReuseTheBlock) {
  Column<std::uint32_t> c;
  c.append(500, 1u);
  const std::size_t relocations = c.relocations();
  for (std::uint32_t cut = 400; cut > 0; cut -= 100) {
    c.truncate(cut);
    c.append(500 - cut, 2u);
    EXPECT_EQ(c.size(), 500u);
    EXPECT_EQ(c[cut - 1], 1u);  // below every cut so far: the first fill
    EXPECT_EQ(c[cut], 2u);
  }
  EXPECT_EQ(c.relocations(), relocations);
}

// ---- aliasing: an argument that is a row of the column itself (catalogue AL1-AL3; DS-739)

TEST_F(TestColumn, APushOfItsOwnRowReadsItBeforeTheBlockMoves) {
  for (std::size_t estimate : {1u, 2u, 3u, 16u, 1000u}) {
    Column<std::uint32_t> first = full(estimate);
    const std::uint32_t firstRow = first[0];
    const std::size_t relocations = first.relocations();
    const std::uint32_t pushed = first.push(first[0]);
    EXPECT_EQ(pushed, first.size() - 1);
    EXPECT_GT(first.relocations(), relocations);
    EXPECT_EQ(first[first.size() - 1], firstRow);

    Column<std::uint32_t> last = full(estimate);
    const std::uint32_t lastRow = last[last.size() - 1];
    last.push(last[last.size() - 1]);
    EXPECT_EQ(last[last.size() - 1], lastRow);
  }
}

TEST_F(TestColumn, AnAppendOfCopiesOfItsOwnRowReadsItBeforeTheBlockMoves) {
  for (std::size_t n : {1u, 2u, 100u, 5000u}) {  // 5000: the block grows several times in one call
    Column<std::uint32_t> c = full(16);
    const std::uint32_t value = c[c.size() - 1];
    const std::uint32_t at = c.append(n, c[c.size() - 1]);
    for (std::size_t i = 0; i < n; ++i) ASSERT_EQ(c[at + static_cast<std::uint32_t>(i)], value) << i;
  }
}

TEST_F(TestColumn, AnAppendOfItsOwnRowsReadsThemBeforeTheBlockMoves) {
  Column<std::uint32_t> whole = full(16);
  std::vector<std::uint32_t> expected = rows(whole);
  expected.insert(expected.end(), expected.begin(), expected.end());
  whole.append(whole.data(), whole.size());  // doubles the column: the source is every row, the block moves
  EXPECT_EQ(rows(whole), expected);

  Column<std::uint32_t> middle = full(16);
  expected = rows(middle);
  expected.insert(expected.end(), expected.begin() + 1, expected.end() - 1);
  middle.append(middle.data() + 1, middle.size() - 2);
  EXPECT_EQ(rows(middle), expected);

  Column<std::uint32_t> one = full(16);
  expected = rows(one);
  expected.push_back(expected.back());
  one.append(one.data() + one.size() - 1, 1);
  EXPECT_EQ(rows(one), expected);
}

TEST_F(TestColumn, AnAppendOfItsOwnRowsThatFitsLeavesTheBlockWhereItWas) {
  Column<std::uint32_t> c(1000);
  c.append(10, 3u);
  const std::uint32_t* block = c.data();
  c.append(c.data(), 10);
  EXPECT_EQ(c.data(), block);
  EXPECT_EQ(c.size(), 20u);
  for (std::uint32_t i = 0; i < 20; ++i) EXPECT_EQ(c[i], 3u);
}

// ---- lifetimes: what a held handle is worth after each operation (catalogue section 1; the design's table)

TEST_F(TestColumn, AnIndexNamesTheSameRowAfterEveryOperationThatMovesTheBlock) {  // L2: index valid
  Column<std::uint32_t> c(2);
  const std::uint32_t row = c.push(77);
  c.append(1000, 1u);  // relocates
  EXPECT_EQ(c[row], 77u);
  c.reserve(c.capacityRows() * 4);  // relocates
  EXPECT_EQ(c[row], 77u);
  c.append(c.data(), c.size());  // relocates, from itself
  EXPECT_EQ(c[row], 77u);
}

TEST_F(TestColumn, APointerIntoTheBlockDiesWhenAPushRelocatesIt) {  // L1
  DRIFT_EXPECT_USE_AFTER_FREE({
    Column<std::uint32_t> c = full(16);
    const std::uint32_t* p = c.data();
    c.push(1);  // relocates
    volatile std::uint32_t read = *p;
    static_cast<void>(read);
  });
}

TEST_F(TestColumn, AReferenceToARowDiesWhenAReserveRelocatesIt) {  // L1
  DRIFT_EXPECT_USE_AFTER_FREE({
    Column<std::uint32_t> c = full(16);
    const std::uint32_t& r = c[0];
    c.reserve(c.capacityRows() * 2);  // relocates
    volatile std::uint32_t read = r;
    static_cast<void>(read);
  });
}

// ---- copies and moves (L14, L15, L17, L18; CST-00052-1)

TEST_F(TestColumn, ACopyIsAColumnOfItsOwn) {
  Column<std::uint32_t> source;
  source.append(100, 1u);
  Column<std::uint32_t> copy = source;
  EXPECT_EQ(rows(copy), rows(source));
  EXPECT_NE(copy.data(), source.data());
  copy[0] = 2;
  source[1] = 3;
  copy.append(1000, 4u);  // the copy relocates; the source does not notice
  EXPECT_EQ(source[0], 1u);
  EXPECT_EQ(copy[1], 1u);
  EXPECT_EQ(source.size(), 100u);
}

TEST_F(TestColumn, ACopyAssignedOverAColumnReplacesItsRows) {
  Column<std::uint32_t> a;
  a.append(10, 1u);
  Column<std::uint32_t> b;
  b.append(500, 2u);
  b = a;
  EXPECT_EQ(rows(b), rows(a));
  b = b;  // a self-copy changes nothing
  EXPECT_EQ(rows(b), rows(a));
}

TEST_F(TestColumn, AMovedColumnKeepsItsRowsWhereTheyWereAndTheSourceIsEmptyAndUsable) {
  Column<std::uint32_t> source;
  source.append(300, 9u);
  const std::uint32_t* block = source.data();
  Column<std::uint32_t> target(std::move(source));
  EXPECT_EQ(target.size(), 300u);
  EXPECT_EQ(target.data(), block);  // the block is handed over, not copied: pointers stay valid in the target
  EXPECT_EQ(target[299], 9u);
  EXPECT_EQ(source.size(), 0u);  // NOLINT(bugprone-use-after-move): the moved-from state is what is tested
  EXPECT_TRUE(source.empty());
  EXPECT_EQ(source.push(5), 0u);  // a moved-from column takes rows as a new one does
  source.append(1000, 6u);
  EXPECT_EQ(source[0], 5u);
  EXPECT_EQ(source[1000], 6u);
}

TEST_F(TestColumn, AMoveAssignedColumnTakesTheOthersRowsAndTheSourceIsEmptyAndUsable) {
  Column<std::uint32_t> source;
  source.append(50, 1u);
  Column<std::uint32_t> target;
  target.append(70, 2u);
  target = std::move(source);
  EXPECT_EQ(target.size(), 50u);
  EXPECT_EQ(target[49], 1u);
  EXPECT_TRUE(source.empty());  // NOLINT(bugprone-use-after-move)
  source.reserve(10);
  source.truncate(0);
  source.reset();
  EXPECT_EQ(source.push(3), 0u);
}

// ---- misuse: refused in a checked build (REQ-00532-1, CST-00057-1; D1/D2: an abort with a message)

TEST_F(TestColumn, ARowAtOrPastTheSizeIsRefused) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Column<std::uint32_t> c(16);
    c.append(5, 1u);
    volatile std::uint32_t read = c[5];  // inside the block's capacity, past the rows
    static_cast<void>(read);
  });
}

TEST_F(TestColumn, ARowCutByATruncateIsRefused) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Column<std::uint32_t> c;
    c.append(10, 1u);
    c.truncate(4);
    volatile std::uint32_t read = c[7];
    static_cast<void>(read);
  });
}

TEST_F(TestColumn, ARowOfAResetColumnIsRefused) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Column<std::uint32_t> c;
    c.append(10, 1u);
    c.reset();
    volatile std::uint32_t read = c[0];
    static_cast<void>(read);
  });
}

TEST_F(TestColumn, ATruncatePastTheSizeIsRefused) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Column<std::uint32_t> c;
    c.append(10, 1u);
    c.truncate(11);
  });
}

// ---- limits: refused in every build, before anything is taken (CST-00055-1, LM1/LM6; a LimitExceeded)

TEST_F(TestColumn, RowsPastTheLastIndexAreRefusedAndTheColumnIsAsItWas) {
  Column<std::uint8_t> c;
  c.append(10, 1);
  const std::size_t capacity = c.capacityRows();
  EXPECT_THROW(c.append(std::size_t{1} << 32, 0), LimitExceeded);  // 2^32 rows: one past the last index
  EXPECT_EQ(c.size(), 10u);
  EXPECT_EQ(c.capacityRows(), capacity);
  EXPECT_EQ(c[9], 1u);
}

TEST_F(TestColumn, ACountWhoseByteSizeWrapsIsRefusedBeforeTakingMemory) {
  Column<std::uint64_t> c;
  const std::size_t wraps = std::numeric_limits<std::size_t>::max() / sizeof(std::uint64_t) + 2;  // n * 8 wraps
  EXPECT_THROW(c.append(wraps, 0), LimitExceeded);
  EXPECT_THROW(c.reserve(wraps), LimitExceeded);
  EXPECT_THROW(Column<std::uint64_t>{wraps}, LimitExceeded);
  EXPECT_TRUE(c.empty());
  EXPECT_EQ(c.relocations(), 0u);
}

TEST_F(TestColumn, ALimitExceededIsALengthError) {
  Column<std::uint8_t> c;
  EXPECT_THROW(c.reserve(std::size_t{1} << 33), std::length_error);
}

}  // namespace
