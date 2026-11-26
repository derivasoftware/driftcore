#include <gtest/gtest.h>

#include "drift/core/layout/SequenceLeast.hpp"

namespace {

/// The least room a sink's marks need (DS-464): none until a sink says what its marks need.
TEST(TestSequenceLeast, ASinkNeedsNoLeastRoomUntilItSaysSo) {
  const drift::core::layout::SequenceLeast none;
  EXPECT_EQ(none.headPad, 0);
  EXPECT_EQ(none.headHeight, 0);
  EXPECT_EQ(none.selfHeight, 0);
  EXPECT_EQ(none.frameGap, 0);
  const drift::core::layout::SequenceLeast terminal{4, 3, 3, 1};
  EXPECT_EQ(terminal.headHeight, 3);
}

}  // namespace
