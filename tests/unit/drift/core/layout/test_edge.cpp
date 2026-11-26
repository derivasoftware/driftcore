#include <gtest/gtest.h>

#include "drift/core/layout/Edge.hpp"

namespace {

/// An edge between two boxes (DS-392), by their numbers in the order the graph is read, telling only whether it points up.
TEST(TestEdge, AnEdgeJoinsTwoBoxesByTheirNumbersAndSaysWhetherItPointsUp) {
  const drift::core::layout::Edge e{2, 1, true};
  EXPECT_EQ(e.from, 2u);
  EXPECT_EQ(e.to, 1u);
  EXPECT_TRUE(e.upward);  // the base sits above what inherits from it
  const drift::core::layout::Edge loose;
  EXPECT_EQ(loose.from, drift::core::layout::Edge::none);  // no box until told
  EXPECT_FALSE(loose.upward);
}

/// An edge orders the layers unless it is told it does not (DS-525): a symmetric relation that bends no hierarchy.
TEST(TestEdge, AnEdgeOrdersTheLayersUnlessToldItDoesNot) {
  const drift::core::layout::Edge e{2, 1, false};
  EXPECT_TRUE(e.layers);
  const drift::core::layout::Edge symmetric{2, 1, false, false};
  EXPECT_FALSE(symmetric.layers);
}

}  // namespace
