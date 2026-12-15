#include <gtest/gtest.h>

#include "drift/core/kind/KindRow.hpp"

namespace {

using drift::core::kind::KindRow;

/// A row is what the table keeps of a kind: a base has no parent, and its ancestors start empty until the table sets
/// them; its traits are the ones it declares of its own.
TEST(TestKindRow, ARowKeepsAKindsIdNameParentFieldsAncestorsAndTraits) {
  KindRow root{5, "design:class", std::nullopt, {"abstract"}, {}, {}};
  EXPECT_EQ(root.name, "design:class");
  EXPECT_FALSE(root.parent.has_value());
  EXPECT_EQ(root.fields, (std::vector<std::string>{"abstract"}));
  EXPECT_TRUE(root.ancestors.empty());
  EXPECT_TRUE(root.traits.empty());
  KindRow child{6, "design:requirement", root.id, {}, {0b1100000u}, {"lifecycle"}};
  EXPECT_EQ(*child.parent, 5u);
  EXPECT_EQ(child.ancestors.front(), 0b1100000u);
  EXPECT_EQ(child.traits, (std::vector<std::string>{"lifecycle"}));
}

}  // namespace
