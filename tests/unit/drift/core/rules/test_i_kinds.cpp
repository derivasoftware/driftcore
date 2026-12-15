#include <gtest/gtest.h>

#include "drift/core/rules/IKinds.hpp"
#include "rules/ShopTool.hpp"

namespace {

namespace t = drift::core::test;

/// A domain answers whether a word is its kind, and which kinds hold constants and namespaces, by its own names.
TEST(TestIKinds, ADomainTellsItsKindsAndWhichHoldConstantsAndNamespaces) {
  const t::ShopDomain shop;
  const drift::core::rules::IKinds& kinds = shop;
  EXPECT_TRUE(kinds.isKind("shop:item"));
  EXPECT_TRUE(kinds.isKind("static"));
  EXPECT_FALSE(kinds.isKind("item"));
  EXPECT_TRUE(kinds.isConstantKind("shop:policy"));
  EXPECT_FALSE(kinds.isConstantKind("shop:item"));
  EXPECT_TRUE(kinds.isNamespaceKind("shop:aisle"));
}

}  // namespace
