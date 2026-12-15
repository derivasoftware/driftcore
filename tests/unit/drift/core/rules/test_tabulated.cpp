#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/rules/Tabulated.hpp"

namespace {

using drift::core::rules::Tabulated;

/// A table answered keeps its headings, a cell per heading per row, how each cell reads, and what each row stands for.
TEST(TestTabulated, ATableKeepsItsHeadingsRowsCellReadingsAndRowIds) {
  const Tabulated t{{"class", "tested"}, {{"Cart", "yes"}, {"Order", "no"}}, {{"", ""}, {"", "against"}}, {"shop::Cart", "shop::Order"}};
  EXPECT_EQ(t.columns.size(), 2u);
  EXPECT_EQ(t.rows[1][1], "no");
  EXPECT_EQ(t.kinds[1][1], "against");
  EXPECT_EQ(t.ids[0], "shop::Cart");
}

}  // namespace
