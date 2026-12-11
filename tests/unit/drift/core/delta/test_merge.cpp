#include <gtest/gtest.h>

#include "drift/core/delta/Merge.hpp"

namespace {

using drift::core::delta::Merge;
using drift::core::delta::Rule;

/// A merge made with nothing said is a lift taken outright, named as a pair of its rule is (REQ-01496-1).
TEST(TestMerge, DefaultsToALiftTakenOutrightAndNamesItsRuleAsAPairDoes) {
  Merge m;
  EXPECT_EQ(m.rule, Rule::Lifted);
  EXPECT_FALSE(m.proposed);
  EXPECT_EQ(m.ruleName(), "lifted");
  m.rule = Rule::Content;
  EXPECT_EQ(m.ruleName(), "content");
}

}  // namespace
