#include <gtest/gtest.h>

#include "drift/core/layout/LanePlace.hpp"

namespace {

/// Where a lane lands (DS-464): its centre and its head's width.
TEST(TestLanePlace, ALaneLandsAtItsCentreWithItsHead) {
  const drift::core::layout::LanePlace p{60, 40};
  EXPECT_EQ(p.centre, 60);
  EXPECT_EQ(p.head, 40);
  EXPECT_EQ(drift::core::layout::LanePlace{}.centre, 0);
}

}  // namespace
