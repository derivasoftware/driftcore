#include <gtest/gtest.h>

#include "drift/core/layout/Frame.hpp"
#include "drift/core/layout/Framer.hpp"
#include "drift/core/layout/Graph.hpp"
#include "drift/core/layout/RouterFactory.hpp"
#include "drift/core/layout/Spacing.hpp"

namespace {

/// Lays out the frames of one graph (DS-370): a box for every frame in the order the graph is read, a whole above
/// its part, and the edge between them routed.
TEST(TestFramer, EveryFrameGetsItsBoxAndTheEdgesAreRouted) {
  drift::core::layout::Frame a, b;
  a.id = "a", a.w = 100, a.h = 40;
  b.id = "b", b.w = 100, b.h = 40;
  drift::core::layout::Frame root;
  root.kids = {a, b};
  drift::core::layout::Graph graph;
  graph.root = &root;
  graph.edges = {{1, 2, false}};  // a above b
  const drift::core::layout::Spacing s;
  const auto placed = drift::core::layout::Framer(graph, s).run(*drift::core::layout::RouterFactory::orthogonal(s));
  ASSERT_EQ(placed.boxes.size(), 3u);
  EXPECT_LT(placed.boxes[1].y + placed.boxes[1].h, placed.boxes[2].y);
  ASSERT_EQ(placed.routes.count(0), 1u);
  EXPECT_GE(placed.routes.at(0).points.size(), 2u);
}

}  // namespace
