#include <gtest/gtest.h>

#include "drift/core/rules/Names.hpp"
#include "rules/ShopTool.hpp"

namespace {

namespace t = drift::core::test;

/// A name resolves in a scope to what the tool says it reaches, and to "" where it reaches nothing.
TEST(TestNames, ANameResolvesInAScopeAsTheToolSays) {
  t::ShopNames names;
  names.resolved[{"Cart", "shop"}] = "shop::Cart";
  const drift::core::rules::Names& n = names;
  EXPECT_EQ(n.resolve("Cart", "shop"), "shop::Cart");
  EXPECT_EQ(n.resolve("Cart", "vendor"), "");
}

}  // namespace
