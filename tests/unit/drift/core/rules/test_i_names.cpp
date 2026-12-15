#include <gtest/gtest.h>

#include "drift/core/rules/INames.hpp"
#include "rules/ShopTool.hpp"

namespace {

namespace t = drift::core::test;

/// A name resolves in a scope to what the tool says it reaches, and to "" where it reaches nothing.
TEST(TestINames, ANameResolvesInAScopeAsTheToolSays) {
  t::ShopNames names;
  names.resolved[{"Cart", "shop"}] = "shop::Cart";
  const drift::core::rules::INames& n = names;
  EXPECT_EQ(n.resolve("Cart", "shop"), "shop::Cart");
  EXPECT_EQ(n.resolve("Cart", "vendor"), "");
}

}  // namespace
