#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/rules/Formula.hpp"
#include "drift/core/rules/FormulaOf.hpp"

namespace {

using drift::core::rules::Formula;
using drift::core::rules::FormulaOf;

/// A formula is a rule's unless its binder says otherwise, and holds nothing until bound.
TEST(TestFormula, AFormulaIsARulesUnlessSaidAndHoldsNothingUntilBound) {
  Formula f;
  EXPECT_EQ(f.of, FormulaOf::Rule);
  EXPECT_FALSE(f.never);
  EXPECT_TRUE(f.ranges.empty() && f.where.empty() && f.filter.empty() && f.claims.empty() && f.parameters.empty() &&
              f.cases.empty() && f.columns.empty() && f.written.empty());
  f.of = FormulaOf::Definition;
  f.parameters = {"a", "b"};
  EXPECT_EQ(f.of, FormulaOf::Definition);
  EXPECT_EQ(f.parameters.size(), 2u);
}

}  // namespace
