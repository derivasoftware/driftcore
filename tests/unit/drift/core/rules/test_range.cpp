#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/rules/Range.hpp"

namespace {

using drift::core::rules::Range;

/// A range binds a variable to every entity of one kind or several, in a scope or the whole model.
TEST(TestRange, ARangeBindsAVariableToEveryEntityOfItsKindsInItsScope) {
  const Range several{{"function", "method"}, "f", "", drift::core::finding::Location{"rules.ds", 1, 5}};
  EXPECT_EQ(several.kinds, (std::vector<std::string>{"function", "method"}));
  EXPECT_EQ(several.variable, "f");
  EXPECT_TRUE(several.scope.empty());
  const Range scoped{{"class"}, "c", "shop"};
  EXPECT_EQ(scoped.scope, "shop");
}

}  // namespace
