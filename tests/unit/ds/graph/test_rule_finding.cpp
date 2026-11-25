#include <gtest/gtest.h>

#include "ds/graph/Finding.hpp"

namespace {

/// A finding of the rule engine is made from its code: the code as printed and its severity come from the catalogue.
TEST(TestRuleFinding, AFindingIsMadeFromItsCode) {
  const auto broken = ds::graph::finding(ds::graph::RuleCode::E_RULE_BROKEN, "broken", {"a.ds", 3}, "shop::r");
  EXPECT_EQ(broken.code, "E-RULE-BROKEN");
  EXPECT_EQ(broken.severity, ds::graph::Severity::error);
  EXPECT_EQ(broken.location.line, 3);
  EXPECT_EQ(broken.subject, "shop::r");
  EXPECT_EQ(ds::graph::finding(ds::graph::RuleCode::W_RULE_NEVER_MATCHES, "", {}).severity, ds::graph::Severity::warning);
}

}  // namespace
