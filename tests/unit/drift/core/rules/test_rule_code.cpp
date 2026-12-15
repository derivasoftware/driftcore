#include <gtest/gtest.h>

#include "drift/core/rules/RuleCode.hpp"

namespace {


/// The places that tell a finding are numbered from 0, as many as kRuleCodes, so a domain lends one code for each.
TEST(TestRuleCode, ThePlacesAreNumberedFromZeroAsManyAsKRuleCodes) {
  using drift::core::rules::RuleCode;
  EXPECT_EQ(static_cast<std::size_t>(RuleCode::Unknown), 0u);
  EXPECT_EQ(static_cast<std::size_t>(RuleCode::NeverMatches) + 1, drift::core::rules::kRuleCodes);
}

}  // namespace
