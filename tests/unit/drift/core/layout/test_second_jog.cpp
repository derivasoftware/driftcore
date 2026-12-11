#include <gtest/gtest.h>

#include <map>
#include <vector>

#include "drift/core/layout/JogDraft.hpp"
#include "drift/core/layout/LegSpan.hpp"
#include "drift/core/layout/Point.hpp"
#include "drift/core/layout/Routing.hpp"
#include "drift/core/layout/SecondJog.hpp"

namespace {

using drift::core::layout::JogDraft;
using drift::core::layout::LegSpan;
using drift::core::layout::Point;
using drift::core::layout::Routing;
using drift::core::layout::SecondJog;

/// Source 0 above target 2, box 1 filling the row between them; boxes 3 and 4, far left and right, leave free
/// columns (DS-1101).
Routing blocked() {
  Routing r;
  r.boxes = {{0, 0, 60, 40}, {0, 120, 60, 40}, {0, 240, 60, 40}, {-200, 0, 20, 40}, {300, 0, 20, 40}};
  r.ends = {{0, 2}};
  r.bands = {{0, {40, 100}}, {1, {160, 200}}, {2, {280, 320}}, {3, {40, 100}}, {4, {40, 100}}};
  return r;
}

TEST(TestSecondJog, ADraftStraightDownThroughABoxPassesItAndOneBesideItDoesNot) {
  const Routing r = blocked();
  const SecondJog second(r, 2);
  EXPECT_TRUE(second.passes(0, 2, {{30, 40}, {30, 240}}, {}));
  EXPECT_FALSE(second.passes(0, 2, {{100, 40}, {100, 240}}, {}));
}

TEST(TestSecondJog, ADraftsFrameIsNoBoxItPasses) {
  Routing r = blocked();
  r.boxes.push_back({-10, 100, 80, 80});  // 5: a frame round box 1 alone
  const SecondJog second(r, 2);
  EXPECT_FALSE(second.passes(0, 2, {{-5, 40}, {-5, 240}}, {}));  // through the frame, beside box 1
}

TEST(TestSecondJog, AnEdgeIsReroutedDownAColumnClearOfTheBox) {
  const Routing r = blocked();
  const SecondJog second(r, 2);
  std::vector<Point> pts = {{30, 40}, {30, 240}};
  std::vector<JogDraft> jogs;
  std::multimap<int, LegSpan> legs = {{30, {0, 40, 240}}};
  ASSERT_TRUE(second.reroute(0, 0, 2, {30, 40}, {30, 240}, pts, jogs, legs));
  ASSERT_EQ(pts.size(), 6u);  // down, across, down the column, across, down; rows not set yet
  const int column = pts[2].x;
  EXPECT_TRUE(column < -1 || column > 61) << "the column clears box 1 by a unit: " << column;
  EXPECT_EQ(jogs.size(), 2u);
  EXPECT_EQ(legs.count(column), 1u);  // its legs are where they now run
  EXPECT_EQ(legs.count(30), 1u);      // the leg into the target; the source sits on the gap, so it has none above
}

TEST(TestSecondJog, AnEdgeWithNoGapAboveItsLowerEndIsNotRerouted) {
  Routing r = blocked();
  r.bands.erase(0);
  const SecondJog second(r, 2);
  std::vector<Point> pts = {{30, 40}, {30, 240}};
  std::vector<JogDraft> jogs;
  std::multimap<int, LegSpan> legs;
  EXPECT_FALSE(second.reroute(0, 0, 2, {30, 40}, {30, 240}, pts, jogs, legs));
  EXPECT_EQ(pts.size(), 2u);
}

TEST(TestSecondJog, AReroutedEdgeIsCostlyWhenItAddsMoreThanTwoCrossings) {
  // edge 0 rerouted: one jog crossing nothing, two jogs crossing the uprights of edges 1..n
  const auto with = [](int uprights) {
    std::map<std::size_t, std::vector<Point>> single = {{0, {{0, 0}, {0, 100}}}}, twice = {{0, {{0, 0}, {0, 50}, {100, 50}, {100, 100}}}};
    for (int k = 1; k <= uprights; ++k) {
      single[k] = twice[k] = {{10 * k, 0}, {10 * k, 100}};
    }
    return SecondJog::costly({0}, single, twice);
  };
  EXPECT_TRUE(with(2).empty());
  EXPECT_EQ(with(3), std::set<std::size_t>{0});
}

}  // namespace
