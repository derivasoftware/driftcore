#include <gtest/gtest.h>

#include "drift/core/rules/IDomain.hpp"
#include "rules/ShopTool.hpp"

namespace {

namespace t = drift::core::test;

/// A domain is its kinds, relations and words, and tells which names lie in a spec not read.
TEST(TestIDomain, ADomainIsItsKindsRelationsAndWordsAndTellsWhatLiesUnread) {
  const t::ShopDomain shop;
  const drift::core::rules::IDomain& domain = shop;
  EXPECT_TRUE(domain.isKind("shop:basket"));
  EXPECT_TRUE(domain.isRelation("holds"));
  EXPECT_EQ(domain.severityField(), "level");
  EXPECT_TRUE(domain.intoUnread("vendor::Catalog"));
  EXPECT_FALSE(domain.intoUnread("shop::Catalog"));
}

}  // namespace
