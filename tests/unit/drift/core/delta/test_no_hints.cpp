#include <gtest/gtest.h>

#include "drift/core/delta/NoHints.hpp"

namespace {

using drift::core::delta::NoHints;

/// With no hints a key is its own name, nothing has a lineage, and a kind is related to itself only (REQ-01474-1).
TEST(TestNoHints, NamesAKeyByItselfGivesNoLineageAndRelatesAKindToItselfOnly) {
  const NoHints hints;
  EXPECT_EQ(hints.name("shop::Cart", "class"), "shop::Cart");
  EXPECT_EQ(hints.lineage("REQ-00004-2", "requirement"), "");
  EXPECT_TRUE(hints.related("class", "class"));
  EXPECT_FALSE(hints.related("function", "method"));
}

/// With no hints no key derives from another, so nothing is lifted (REQ-01496-1).
TEST(TestNoHints, SaysNoKeyDerivesFromAnother) {
  const NoHints hints;
  EXPECT_FALSE(hints.inheritsFrom("shop::Cart", "shop::Base"));
}

}  // namespace
