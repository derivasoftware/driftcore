#include <gtest/gtest.h>

#include "drift/core/kind/KindRow.hpp"

namespace {

using drift::core::kind::KindRow;

/// A row is what the table keeps of a kind: a root has no parent, and its ancestors start empty until the table sets them.
TEST(TestKindRow, ARowKeepsAKindsIdNameParentFieldsAndAncestors) {
  KindRow root{drift::core::kind::kindId(1, 0), "class", std::nullopt, {"abstract"}, {}};
  EXPECT_EQ(root.name, "class");
  EXPECT_FALSE(root.parent.has_value());
  EXPECT_EQ(root.fields, (std::vector<std::string>{"abstract"}));
  EXPECT_TRUE(root.ancestors.empty());
  KindRow child{drift::core::kind::kindId(1, 1), "abstract-class", root.id, {}, {0b11u}};
  EXPECT_EQ(*child.parent, drift::core::kind::kindId(1, 0));
  EXPECT_EQ(child.ancestors.front(), 0b11u);
}

}  // namespace
