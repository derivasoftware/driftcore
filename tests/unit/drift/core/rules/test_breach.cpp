#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/rules/Breach.hpp"

namespace {

using drift::core::rules::Breach;

/// A break keeps what each range was bound to, what witnesses it, and where the rule is written.
TEST(TestBreach, ABreakKeepsItsBindingsItsWitnessAndTheRulesPlace) {
  const Breach b{{{"c", "shop::Cart"}}, {{"r", "REQ-1"}}, drift::core::finding::Location{"rules.ds", 7, 3}};
  EXPECT_EQ(b.bindings.front().second, "shop::Cart");
  EXPECT_EQ(b.witness.front().first, "r");
  EXPECT_EQ(b.location.line, 7);
}

}  // namespace
