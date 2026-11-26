#include <gtest/gtest.h>

#include "drift/core/layout/DividerPlace.hpp"

namespace {

/// Where an else lands (DS-464): which of its frame's it is, and its line.
TEST(TestDividerPlace, AnElseSaysWhichItIsAndWhereItsLineGoes) {
  const drift::core::layout::DividerPlace d{1, 150};
  EXPECT_EQ(d.index, 1u);
  EXPECT_EQ(d.y, 150);
}

}  // namespace
