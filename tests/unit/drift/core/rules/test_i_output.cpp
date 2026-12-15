#include <gtest/gtest.h>

#include "drift/core/rules/IOutput.hpp"
#include "rules/ShopTool.hpp"

namespace {

namespace t = drift::core::test;

/// What the engine hands back reaches the tool as it was handed: breaches, tables, what a rule speaks of, and restated
/// formulas.
TEST(TestIOutput, WhatIsHandedBackReachesTheToolAsHanded) {
  t::ShopOutput shop;
  drift::core::rules::IOutput& out = shop;
  out.breach("shop:R1", {{{"c", "shop::Cart"}}, {}, {"/work/r.ds", 2, 1, 0, 0}});
  out.tabulate("shop:T1", {{"name"}, {{"Cart"}}, {{""}}, {"shop::Cart"}});
  out.speak("shop:R1", "shop::Cart");
  out.restate("shop:R1", drift::core::rules::Formula{});
  ASSERT_EQ(shop.breaches.size(), 1u);
  EXPECT_EQ(shop.breaches[0].second.bindings[0].second, "shop::Cart");
  EXPECT_EQ(shop.tables[0].second.ids, (std::vector<std::string>{"shop::Cart"}));
  EXPECT_EQ(shop.spoken[0], (std::pair<std::string, std::string>{"shop:R1", "shop::Cart"}));
  EXPECT_EQ(shop.restated[0].first, "shop:R1");
}

}  // namespace
