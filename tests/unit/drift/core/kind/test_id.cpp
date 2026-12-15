#include <gtest/gtest.h>

#include <set>
#include <unordered_set>

#include "drift/core/kind/Id.hpp"

namespace {

using drift::core::kind::Id;

/// An identity is the text the domain writes, empty until given, equal by its text, ordered and hashed by it.
TEST(TestId, AnIdentityIsItsTextComparedOrderedAndHashedByIt) {
  EXPECT_TRUE(Id().empty());
  const Id cart("shop::Cart");
  EXPECT_FALSE(cart.empty());
  EXPECT_EQ(cart.value, "shop::Cart");
  EXPECT_EQ(cart, Id("shop::Cart"));
  EXPECT_NE(cart, Id("shop::Order"));
  EXPECT_LT(cart, Id("shop::Order"));
  EXPECT_EQ((std::set<Id>{Id("b"), Id("a"), Id("b")}).size(), 2u);
  EXPECT_EQ((std::unordered_set<Id>{cart}).count(Id("shop::Cart")), 1u);
}

}  // namespace
