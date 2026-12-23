#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "drift/core/layout/EngineFactory.hpp"
#include "drift/core/layout/Frame.hpp"
#include "drift/core/layout/Graph.hpp"
#include "drift/core/layout/Placement.hpp"
#include "drift/core/layout/RouterFactory.hpp"
#include "drift/core/layout/Spacing.hpp"

namespace {

using drift::core::layout::Box;
using drift::core::layout::EngineFactory;
using drift::core::layout::Frame;
using drift::core::layout::Graph;
using drift::core::layout::Placement;
using drift::core::layout::RouterFactory;
using drift::core::layout::Spacing;

/// An edge between containers jogs in the gap between its ends where it passes the fewest boxes (DS-1086,
/// REQ-01502-1): the layered engine with the orthogonal router, over two containers one above the other.
class TestEdgesBetweenContainers : public ::testing::Test {
 protected:
  static Frame leaf(const std::string& id, double w, double h) {
    Frame f;
    f.id = id;
    f.w = w;
    f.h = h;
    return f;
  }
  static Frame container(const std::string& id, std::vector<Frame> kids) {
    Frame c;
    c.id = id;
    c.arrangement = Frame::Arrangement::Layered;
    c.label = 24;
    c.kids = std::move(kids);
    return c;
  }
  /// Whether a segment of the route passes through the box, its ends aside.
  static bool through(const drift::core::layout::Route& r, const Box& b) {
    for (std::size_t i = 0; i + 1 < r.points.size(); ++i) {
      const auto [x0, y0] = r.points[i];
      const auto [x1, y1] = r.points[i + 1];
      if (x0 == x1 && b.x < x0 && x0 < b.x + b.w && std::min(y0, y1) < b.y + b.h && b.y < std::max(y0, y1)) return true;
      if (y0 == y1 && b.y < y0 && y0 < b.y + b.h && std::min(x0, x1) < b.x + b.w && b.x < std::max(x0, x1)) return true;
    }
    return false;
  }
};

// @verifies VER-01503-1
TEST_F(TestEdgesBetweenContainers, AnEdgeIntoAContainerJogsBelowTheBoxAboveItsEndInsteadOfDroppingThroughIt) {
  // root 0; upper 1 holding source 2; lower 3 holding over 4 above target 5 (narrow, under over's middle) and wide 6
  // beside over, which widens lower so that upper, centred over it, has the source right of over. Dropping from the
  // gap between the containers, the edge's leg would cross over; the gap between over and target leaves both legs
  // clear
  Frame root;
  root.kids = {container("upper", {leaf("source", 60, 30)}),
               container("lower", {leaf("over", 100, 30), leaf("target", 40, 30), leaf("wide", 300, 30)})};
  Graph g;
  g.root = &root;
  g.edges = {{4, 5, false}, {2, 5, false}};  // over above target in lower; source, in upper, to target
  Spacing s;
  const Placement placed = EngineFactory::layered(s, RouterFactory::orthogonal(s))->place(g);
  ASSERT_EQ(placed.routes.count(1), 1u);
  const Box& over = placed.boxes[4];
  const Box& target = placed.boxes[5];
  const Box& source = placed.boxes[2];
  ASSERT_GT(source.x + source.w / 2, over.x + over.w);  // the source's leg is clear of over
  ASSERT_LT(over.y + over.h, target.y);  // over is above target, and spans its column
  ASSERT_LT(over.x, target.x + target.w / 2);
  ASSERT_GT(over.x + over.w, target.x + target.w / 2);
  EXPECT_FALSE(through(placed.routes.at(1), over));
}

// @verifies VER-01546-1
TEST_F(TestEdgesBetweenContainers, AnEdgeWhoseEveryGapPassesABoxGoesRoundItByASecondJog) {
  // root 0; upper 1 holding source 2; lower 3 holding over 4 above target 5, over as wide as the row: whichever gap
  // the edge from source to target turns in, one of its legs crosses over. It goes round over by a second jog down a
  // column beside it (DS-1101, REQ-01545-1)
  Frame root;
  root.kids = {container("upper", {leaf("source", 60, 30)}), container("lower", {leaf("over", 400, 30), leaf("target", 40, 30)})};
  Graph g;
  g.root = &root;
  g.edges = {{4, 5, false}, {2, 5, false}};
  Spacing s;
  const Placement placed = EngineFactory::layered(s, RouterFactory::orthogonal(s))->place(g);
  ASSERT_EQ(placed.routes.count(1), 1u);
  const Box& over = placed.boxes[4];
  const Box& source = placed.boxes[2];
  const Box& target = placed.boxes[5];
  ASSERT_LT(over.x, source.x + source.w / 2);  // over spans both ends' columns: one jog would cross it
  ASSERT_GT(over.x + over.w, source.x + source.w / 2);
  ASSERT_LT(over.x, target.x + target.w / 2);
  ASSERT_GT(over.x + over.w, target.x + target.w / 2);
  ASSERT_LT(over.y + over.h, target.y);
  EXPECT_FALSE(through(placed.routes.at(1), over));
  EXPECT_EQ(placed.routes.at(1).points.size(), 6u);  // down, across, down beside over, across, down
}

}  // namespace
