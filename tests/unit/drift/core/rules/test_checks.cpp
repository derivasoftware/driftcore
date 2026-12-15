#include <gtest/gtest.h>

#include "drift/core/rules/Checks.hpp"
#include "rules/ShopTool.hpp"

namespace {

namespace t = drift::core::test;

/// A place tells the code the domain lends for it, made by the domain's catalogue with its severity.
TEST(TestChecks, APlaceTellsTheCodeTheDomainLendsMadeByItsCatalogue) {
  const drift::core::finding::Catalogue<drift::core::finding::CodeId> catalogue(t::shopCodes(), t::shopSeverities());
  const auto checks = t::shopChecks(catalogue);
  using drift::core::rules::RuleCode;
  EXPECT_EQ(checks.codeOf(RuleCode::Broken), drift::core::finding::CodeId(6));
  const auto f = checks.finding(RuleCode::BrokenWarning, "shop:R1 is broken", {"/work/r.ds", 1, 1, 0, 0}, "shop:R1");
  EXPECT_EQ(f.code, "SHOP-ADVISORY-BROKEN");
  EXPECT_EQ(catalogue.severityOf(f.severity).name, "warning");
  EXPECT_EQ(f.subject, "shop:R1");
  EXPECT_EQ(f.location.file, "/work/r.ds");
}

}  // namespace
