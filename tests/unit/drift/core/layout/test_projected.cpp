#include <gtest/gtest.h>

#include "drift/core/layout/Projected.hpp"

namespace {

/// An edge projected is between two kids (DS-392).
TEST(TestProjected, ItIsEmptyUntilItIsTold) {
  const drift::core::layout::Projected v;
  EXPECT_EQ(v.upper + v.lower, 0);
  EXPECT_EQ(v.edge, 0u);
}

}  // namespace
