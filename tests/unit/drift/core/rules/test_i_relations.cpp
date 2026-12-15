#include <gtest/gtest.h>

#include "drift/core/rules/IRelations.hpp"
#include "rules/ShopTool.hpp"

namespace {

namespace t = drift::core::test;

/// A domain tells its relations and which kinds each may leave or reach, by descent; on what it says nothing of, it
/// joins.
TEST(TestIRelations, ADomainTellsItsRelationsAndTheKindsEachJoinsByDescent) {
  const t::ShopDomain shop;
  const drift::core::rules::IRelations& relations = shop;
  EXPECT_TRUE(relations.isRelation("holds"));
  EXPECT_FALSE(relations.isRelation("owns"));
  EXPECT_TRUE(relations.joins("holds", "shop:aisle", true));
  EXPECT_FALSE(relations.joins("holds", "shop:item", true));
  EXPECT_TRUE(relations.joins("holds", "shop:policy", false));  // static, by descent
  EXPECT_FALSE(relations.joins("holds", "shop:checkout", false));
  EXPECT_TRUE(relations.joins("owns", "shop:checkout", false));
}

}  // namespace
