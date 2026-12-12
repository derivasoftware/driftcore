#include <gtest/gtest.h>

#include "drift/core/scene/Map.hpp"
#include "viewer/ShopScene.hpp"

namespace {

using drift::core::scene::Map;
using drift::core::testing::HashIdentities;
using drift::core::testing::ShopScene;

/// An identity lands on itself, else on the nearest node that encloses it; a behaviour on its subject.
TEST(TestMap, AnIdentityLandsOnTheNearestNodeAndABehaviourOnItsSubject) {
  const HashIdentities identities;
  const auto document = ShopScene::make();
  const Map map(document.nodes, identities);
  EXPECT_EQ(map.land("shop::Cart"), "shop::Cart");
  EXPECT_EQ(map.land("shop::Cart::add::line"), "shop::Cart::add");
  EXPECT_EQ(map.land("shop::Cart::checkout#seq/declined"), "shop::Cart::checkout");
  EXPECT_EQ(map.land("elsewhere::X"), "");
  EXPECT_TRUE(map.has("shop::Line"));
  EXPECT_EQ(map.parentOf("shop::Line::price"), "shop::Line");
  EXPECT_EQ(map.parentOf("shop"), "");
}

}  // namespace
