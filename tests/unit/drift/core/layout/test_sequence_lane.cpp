#include <gtest/gtest.h>

#include "drift/core/layout/SequenceLane.hpp"

namespace {

/// A lane of a sequence graph (DS-464): a box head with no label until it is given one.
TEST(TestSequenceLane, ALaneIsABoxHeadWithNoLabelUntilGivenOne) {
  const drift::core::layout::SequenceLane lane;
  EXPECT_EQ(lane.labelLength, 0u);
  EXPECT_FALSE(lane.actor);
  EXPECT_TRUE((drift::core::layout::SequenceLane{6, true}).actor);
}

}  // namespace
