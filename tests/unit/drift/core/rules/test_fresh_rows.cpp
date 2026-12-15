#include <gtest/gtest.h>

#include "drift/core/rules/FreshRows.hpp"

namespace {

using drift::core::rules::FreshRows;

/// A pass of a recursive definition reads, at one call of a body, the tuples the pass before found (REQ-01662-1):
/// none until it is told which.
TEST(TestFreshRows, ACallReadsTheTuplesItIsToldAndNoneByDefault) {
  const FreshRows none;
  EXPECT_EQ(none.to - none.from, 0u);
  const FreshRows pass{1, 4, 9};
  EXPECT_EQ(pass.literal, 1u);
  EXPECT_EQ(pass.to - pass.from, 5u);
}

}  // namespace
