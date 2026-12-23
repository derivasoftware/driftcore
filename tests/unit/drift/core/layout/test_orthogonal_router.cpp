#include <gtest/gtest.h>

#include <algorithm>

#include "drift/core/layout/OrthogonalRouter.hpp"
#include "drift/core/layout/Routing.hpp"
#include "drift/core/layout/Spacing.hpp"

namespace {

/// Routes orthogonal through the layers (DS-185, DS-392): an edge from the bottom of one box to the top of the one
/// below, and a box's relation with itself out by its right side and back.
TEST(TestOrthogonalRouter, AnEdgeGoesDownBetweenTheBoxesAndALoopGoesOutOnTheRight) {
  drift::core::layout::Routing r;
  r.boxes = {{0, 0, 100, 40}, {0, 100, 100, 40}};
  r.ends = {{0, 1}, {0, 0}};
  const auto routes = drift::core::layout::OrthogonalRouter(drift::core::layout::Spacing{}).route(r);
  ASSERT_EQ(routes.count(0), 1u);
  const auto& down = routes.at(0).points;
  ASSERT_EQ(down.size(), 2u);
  EXPECT_DOUBLE_EQ(down.front().first, 50);
  EXPECT_DOUBLE_EQ(down.front().second, 40);  // the bottom of the upper box
  EXPECT_DOUBLE_EQ(down.back().second, 100);  // the top of the lower one
  ASSERT_EQ(routes.count(1), 1u);
  const auto& loop = routes.at(1).points;
  ASSERT_EQ(loop.size(), 4u);
  EXPECT_DOUBLE_EQ(loop[0].first, 100);  // out of the right side
  EXPECT_DOUBLE_EQ(loop[1].first, 136);  // three lanes of 12 out
  EXPECT_DOUBLE_EQ(loop[0].second, 10);  // a quarter down the box
  EXPECT_DOUBLE_EQ(loop[2].second, 30);  // and back a quarter from its bottom
}

/// An edge that orders no layer, between two boxes of one row with another between them, goes round underneath; the
/// same edge with nothing between, or one that orders the layers, goes straight across (DS-525).
TEST(TestOrthogonalRouter, AnEdgeThatOrdersNoLayerGoesRoundUnderneathWhatLiesBetween) {
  drift::core::layout::Routing r;
  r.boxes = {{0, 0, 60, 40}, {100, 0, 60, 40}, {200, 0, 60, 40}};
  r.ends = {{0, 2}, {0, 1}};
  r.bands = {{0, {40, 80}}, {1, {40, 80}}, {2, {40, 80}}};
  r.outside = {0, 1};
  const auto routes = drift::core::layout::OrthogonalRouter(drift::core::layout::Spacing{}).route(r);
  const auto& round = routes.at(0).points;  // 0 to 2, box 1 between them
  EXPECT_DOUBLE_EQ(round.front().second, 40);  // out of the bottom of 0
  EXPECT_DOUBLE_EQ(round.back().second, 40);   // into the bottom of 2
  double lowest = 0;
  for (const auto& p : round) lowest = std::max(lowest, p.second);
  EXPECT_GT(lowest, 40);  // along the gap under the row
  const auto& beside = routes.at(1).points;  // 0 to 1, nothing between
  EXPECT_DOUBLE_EQ(beside.front().first, 60);  // out of the right side of 0, straight across
  r.outside.clear();
  const auto ordered = drift::core::layout::OrthogonalRouter(drift::core::layout::Spacing{}).route(r);
  EXPECT_DOUBLE_EQ(ordered.at(0).points.front().first, 60);  // an edge that orders the layers goes across, as before
}

/// Whether a route passes through a box: a segment strictly inside it.
bool through(const drift::core::layout::Route& r, const drift::core::layout::Rect& b) {
  for (std::size_t i = 0; i + 1 < r.points.size(); ++i) {
    const auto [x0, y0] = r.points[i];
    const auto [x1, y1] = r.points[i + 1];
    if (x0 == x1 && b.x < x0 && x0 < b.x + b.w && std::min(y0, y1) < b.y + b.h && b.y < std::max(y0, y1)) return true;
    if (y0 == y1 && b.y < y0 && y0 < b.y + b.h && std::min(x0, x1) < b.x + b.w && b.x < std::max(x0, x1)) return true;
  }
  return false;
}

/// Two gaps lie between the ends of an edge with no waypoints: under its upper end, where its lower leg would drop
/// through the box over its lower end, and under that box, where nothing is in its way (DS-1086, REQ-01502-1).
drift::core::layout::Routing twoGaps() {
  drift::core::layout::Routing r;
  r.boxes = {{300, 0, 60, 40}, {0, 120, 200, 40}, {80, 220, 40, 40}};  // the source; over; the target, under over
  r.ends = {{0, 2}};
  r.bands = {{0, {40, 100}}, {1, {160, 200}}, {2, {260, 300}}};
  return r;
}

TEST(TestOrthogonalRouter, AnEdgeJogsInTheGapWhereItPassesFewerBoxes) {
  const drift::core::layout::Routing r = twoGaps();
  const auto routes = drift::core::layout::OrthogonalRouter(drift::core::layout::Spacing{}).route(r);
  ASSERT_EQ(routes.count(0), 1u);
  EXPECT_FALSE(through(routes.at(0), r.boxes[1]));
}

/// The gap under over would stretch the edge's upper leg 5 units beside another edge's last leg, which drops at 335
/// into a box of over's row: two lines read as one, so the edge keeps the gap under its upper end (seen in CL_Python).
TEST(TestOrthogonalRouter, AnEdgeKeepsItsGapRatherThanRunAlongsideAnotherEdgesLeg) {
  drift::core::layout::Routing r = twoGaps();
  r.boxes.push_back({420, 0, 60, 40});   // 3: the other edge's source, beside the first's
  r.boxes.push_back({333, 110, 4, 40});  // 4: its target, in over's row, its top at x 335
  r.ends.push_back({3, 4});
  r.bands[3] = {40, 100};
  r.bands[4] = {160, 200};
  const auto routes = drift::core::layout::OrthogonalRouter(drift::core::layout::Spacing{}).route(r);
  ASSERT_EQ(routes.count(0), 1u);
  for (const auto& p : routes.at(0).points)
    if (p.first == 330) EXPECT_LE(p.second, 100) << "the upper leg ends in the gap under the source";
  // not along the other's leg in the gap under over; round over by a second jog instead (DS-1101)
  EXPECT_FALSE(through(routes.at(0), r.boxes[1]));
}

/// An edge straight down from source 0 to target 2 through box 1, which fills a row between them, with `legs` other
/// edges on each side of it, each straight down from the source's row to a box beside 1: every column clear of boxes
/// lies past them, and the second jog that reaches it crosses them all. Boxes 3 and 4, far left and right, leave free
/// columns (DS-1101).
drift::core::layout::Routing fenced(int legs) {
  drift::core::layout::Routing r;
  r.boxes = {{0, 0, 60, 40}, {0, 120, 60, 40}, {0, 240, 60, 40}, {-200, 0, 20, 40}, {300, 0, 20, 40}};
  r.ends = {{0, 2}};
  r.bands = {{0, {40, 100}}, {1, {160, 200}}, {2, {280, 320}}, {3, {40, 100}}, {4, {40, 100}}};
  for (int k = 0; k < legs; ++k)
    for (const int x : {-10 - 20 * k, 66 + 20 * k}) {  // a leg at x + 2, 20 apart: no column between two
      const int from = static_cast<int>(r.boxes.size());
      r.boxes.push_back({x, 0, 4, 40});
      r.boxes.push_back({x, 120, 4, 40});
      r.ends.push_back({from, from + 1});
      r.bands[from] = {40, 100};
      r.bands[from + 1] = {160, 200};
    }
  return r;
}

TEST(TestOrthogonalRouter, AnEdgeWhoseEveryGapPassesABoxGoesRoundItByASecondJog) {
  const drift::core::layout::Routing r = fenced(0);
  const auto routes = drift::core::layout::OrthogonalRouter(drift::core::layout::Spacing{}).route(r);
  ASSERT_EQ(routes.count(0), 1u);
  EXPECT_FALSE(through(routes.at(0), r.boxes[1]));
  EXPECT_EQ(routes.at(0).points.size(), 6u);  // down, across, down a free column, across, down
}

TEST(TestOrthogonalRouter, ASecondJogIsTakenWhenItAddsTwoCrossingsAndNotThree) {
  const drift::core::layout::Routing two = fenced(2), three = fenced(3);
  const auto routed = drift::core::layout::OrthogonalRouter(drift::core::layout::Spacing{}).route(two);
  EXPECT_FALSE(through(routed.at(0), two.boxes[1]));  // round box 1, across the two legs on one side
  const auto kept = drift::core::layout::OrthogonalRouter(drift::core::layout::Spacing{}).route(three);
  EXPECT_TRUE(through(kept.at(0), three.boxes[1]));  // three crossings: straight down through it, as before
  EXPECT_EQ(kept.at(0).points.size(), 2u);
}

}  // namespace
