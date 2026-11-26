#include <gtest/gtest.h>

#include "drift/core/layout/Frame.hpp"
#include "drift/core/layout/Graph.hpp"

namespace {

/// What an engine is given to place (DS-392): it refers to the boxes and owns none, and asks for no width it is not
/// given.
TEST(TestGraph, AGraphRefersToItsBoxesAndHoldsNoShelfUntilTold) {
  drift::core::layout::Graph graph;
  EXPECT_EQ(graph.root, nullptr);
  EXPECT_TRUE(graph.edges.empty());
  EXPECT_DOUBLE_EQ(graph.maxWidth, 0);
  EXPECT_FALSE(graph.following);
  const drift::core::layout::Frame root;
  graph.root = &root;
  graph.edges.push_back({1, 2, true});
  EXPECT_EQ(graph.root, &root);
  EXPECT_TRUE(graph.edges.front().upward);
}

}  // namespace
