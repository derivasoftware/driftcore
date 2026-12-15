#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/rules/WrittenClause.hpp"

namespace {

using drift::core::rules::WrittenClause;

/// A clause line keeps its key, its place and its parts' places in the order written.
TEST(TestWrittenClause, AClauseLineKeepsItsKeyItsPlaceAndItsPartsPlaces) {
  const WrittenClause where{"where", drift::core::finding::Location{"rules.ds", 2, 3},
                            {drift::core::finding::Location{"rules.ds", 2, 9}, drift::core::finding::Location{"rules.ds", 2, 30}}};
  EXPECT_EQ(where.key, "where");
  EXPECT_EQ(where.location.line, 2);
  EXPECT_EQ(where.parts.size(), 2u);
  EXPECT_EQ(where.parts[1].column, 30);
}

}  // namespace
