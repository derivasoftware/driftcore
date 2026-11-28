#include <gtest/gtest.h>

#include <stdexcept>

#include "drift/core/finding/SeverityTable.hpp"
#include "driftspec/Severities.hpp"

namespace {

using drift::core::finding::SeverityId;
using drift::core::finding::SeverityTable;

/// A table holds its rows as the language hands them, in order: DriftSpec's (DS-379, DS-386), error fails, warning
/// does not, coverage is kept apart and an
/// editor shows it as information.
TEST(TestSeverityTable, ATableHoldsTheLanguagesRowsInOrder) {
  const SeverityTable table = driftspec::severities();
  ASSERT_EQ(table.size(), 3U);
  const auto& rows = table.rows();
  EXPECT_EQ(rows[0].name, "error");
  EXPECT_TRUE(rows[0].fails);
  EXPECT_FALSE(rows[0].keptApart);
  EXPECT_EQ(rows[0].editor, "error");
  EXPECT_EQ(rows[1].name, "warning");
  EXPECT_FALSE(rows[1].fails);
  EXPECT_FALSE(rows[1].keptApart);
  EXPECT_EQ(rows[1].editor, "warning");
  EXPECT_EQ(rows[2].name, "coverage");
  EXPECT_FALSE(rows[2].fails);
  EXPECT_TRUE(rows[2].keptApart);
  EXPECT_EQ(rows[2].editor, "information");
}

/// A language's table is its own: a severity is a place in it, and a place it does not hold is told.
TEST(TestSeverityTable, ASeverityIsAPlaceInItsLanguagesTable) {
  const SeverityTable table({{"error", true, false, "error"}, {"warning", false, false, "warning"},
                             {"note", false, false, "information"}});
  EXPECT_EQ(table.rowOf(SeverityId{2}).name, "note");
  EXPECT_FALSE(table.rowOf(SeverityId{2}).fails);
  EXPECT_TRUE(table.holds(SeverityId{2}));
  EXPECT_FALSE(table.holds(SeverityId{3}));
  EXPECT_THROW(table.rowOf(SeverityId{3}), std::out_of_range);
}

/// A table with no row, a nameless row or two rows of one name is not made.
TEST(TestSeverityTable, ATableThatCannotBeReadIsNotMade) {
  EXPECT_THROW(SeverityTable({}), std::invalid_argument);
  EXPECT_THROW(SeverityTable({{"", true, false, "error"}}), std::invalid_argument);
  EXPECT_THROW(SeverityTable({{"note", false, false, "hint"}, {"note", false, false, "information"}}),
               std::invalid_argument);
}

}  // namespace
