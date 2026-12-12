#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <map>
#include <random>
#include <set>
#include <tuple>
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

/// What a reroute leaves: whether it took the edge, and its draft, the jogs and the legs, as plain tuples.
using Outcome = std::tuple<bool, std::vector<std::pair<int, int>>, std::vector<std::tuple<std::size_t, std::size_t, int, int, int, int>>,
                           std::vector<std::tuple<int, std::size_t, int, int>>>;
Outcome outcome(bool took, const std::vector<Point>& pts, const std::vector<JogDraft>& jogs, const std::multimap<int, LegSpan>& legs) {
  Outcome o;
  std::get<0>(o) = took;
  for (const Point& p : pts) std::get<1>(o).push_back({p.x, p.y});
  for (const JogDraft& j : jogs) std::get<2>(o).push_back({j.edge, j.index, j.fromX, j.toX, j.bandTop, j.bandBottom});
  for (const auto& [x, l] : legs) std::get<3>(o).push_back({x, l.edge, l.y0, l.y1});
  return o;
}

/// The columns reroute weighs hold the one a scan of every column picks (DS-1101: weighing every column cost a drawing
/// of a hundred classes 8 times its instruction budget). Generated layouts: rows of boxes, now and then a frame, an
/// edge down or up between two rows, other edges' legs and jogs about it; the oracle is reroute given every column.
TEST(TestSecondJog, TheColumnsItWeighsPickTheColumnAScanOfEveryColumnPicks) {
  std::mt19937 rng(1101);
  const auto any = [&rng](int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(rng); };
  int took = 0;
  std::size_t weighed = 0, every = 0;
  for (int layout = 0; layout < 400; ++layout) {
    Routing r;
    std::vector<std::vector<int>> rows(any(3, 5));
    for (std::size_t row = 0; row < rows.size(); ++row) {
      const int y = static_cast<int>(row) * 120;
      for (int x = any(-60, 0); x < 600; x += any(20, 140)) {
        const int w = any(4, 90);
        rows[row].push_back(static_cast<int>(r.boxes.size()));
        r.bands[static_cast<int>(r.boxes.size())] = {y + 40, y + 100};
        r.boxes.push_back({x, y, w, 40});
        x += w;
      }
      if (any(0, 3) == 0) r.boxes.push_back({any(-80, 200), y - 10, any(100, 300), 60});  // a frame round some of the row
    }
    const std::size_t upper = any(0, static_cast<int>(rows.size()) - 2);
    const std::size_t lower = any(static_cast<int>(upper) + 1, static_cast<int>(rows.size()) - 1);
    const int u = rows[upper][any(0, static_cast<int>(rows[upper].size()) - 1)];
    const int l = rows[lower][any(0, static_cast<int>(rows[lower].size()) - 1)];
    const bool down = any(0, 1) == 1;
    const int f = down ? u : l, t = down ? l : u;
    const auto& U = r.boxes[u];
    const auto& L = r.boxes[l];
    const Point top{U.x + any(0, U.w), U.y + U.h}, bottom{L.x + any(0, L.w), L.y};
    std::vector<JogDraft> jogs;
    std::multimap<int, LegSpan> legs = {{top.x, {0, top.y, any(top.y, bottom.y)}}};
    for (int k = any(0, 12); k > 0; --k) {
      const int y0 = any(0, 500);
      legs.insert({any(-100, 700), {static_cast<std::size_t>(any(1, 6)), y0, y0 + any(1, 200)}});
    }
    for (int k = any(0, 8); k > 0; --k) {
      const int band = 40 + 120 * any(0, static_cast<int>(rows.size()) - 1);
      jogs.push_back({static_cast<std::size_t>(any(1, 6)), 0, any(-100, 700), any(-100, 700), band, band + 60});
    }
    const int air = any(2, 12);
    const SecondJog second(r, air);
    int minX = r.boxes[0].x, maxX = r.boxes[0].x + r.boxes[0].w;
    for (const auto& b : r.boxes) minX = std::min(minX, b.x), maxX = std::max(maxX, b.x + b.w);
    std::vector<int> all;
    for (int x = minX - 2; x <= maxX + 2; ++x) all.push_back(x);
    const Point a = down ? top : bottom, b = down ? bottom : top;
    std::vector<Point> pts1 = {a, b}, pts2 = {a, b};
    std::vector<JogDraft> jogs1 = jogs, jogs2 = jogs;
    std::multimap<int, LegSpan> legs1 = legs, legs2 = legs;
    const bool t1 = second.reroute(0, f, t, a, b, pts1, jogs1, legs1);
    const bool t2 = second.reroute(0, f, t, a, b, pts2, jogs2, legs2, all);
    ASSERT_EQ(outcome(t1, pts1, jogs1, legs1), outcome(t2, pts2, jogs2, legs2)) << "layout " << layout;
    took += t1;
    weighed += second.columns(legs, jogs, a.x, b.x).size();
    every += all.size();
  }
  EXPECT_GT(took, 100) << "too few layouts rerouted to say much";
  EXPECT_LT(weighed * 2, every) << "the columns weighed are not fewer than every column";
}

/// The crossings costly counted before DS-1101 sped it up, kept here as they were: every segment of one route against
/// every segment of the other.
int crossingsAsBefore(const std::vector<Point>& a, const std::vector<Point>& b) {
  int n = 0;
  for (std::size_t p = 0; p + 1 < a.size(); ++p)
    for (std::size_t q = 0; q + 1 < b.size(); ++q)
      for (const auto& [h0, h1, v0, v1] : {std::make_tuple(a[p], a[p + 1], b[q], b[q + 1]), std::make_tuple(b[q], b[q + 1], a[p], a[p + 1])})
        n += h0.y == h1.y && v0.x == v1.x && std::min(h0.x, h1.x) < v0.x && v0.x < std::max(h0.x, h1.x) &&
             std::min(v0.y, v1.y) < h0.y && h0.y < std::max(v0.y, v1.y);
  return n;
}

/// costly picks what it picked counting every pair of segments (DS-1101): generated routes, upright, flat, of no
/// length, aslant, touching at ends, crossing or apart; the oracle is crossingsAsBefore.
TEST(TestSecondJog, CostlyPicksTheEdgesItPickedCountingEveryPairOfSegments) {
  std::mt19937 rng(1102);
  const auto any = [&rng](int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(rng); };
  int picked = 0;
  for (int layout = 0; layout < 400; ++layout) {
    const auto route = [&]() {
      std::vector<Point> pts = {{any(0, 200), any(0, 200)}};
      for (int k = any(1, 6); k > 0; --k) {
        Point p = pts.back();
        switch (any(0, 5)) {
          case 0: case 1: p.x = any(0, 200); break;  // flat
          case 2: case 3: p.y = any(0, 200); break;  // upright
          case 4: break;                              // of no length
          default: p = {any(0, 200), any(0, 200)};    // aslant
        }
        pts.push_back(p);
      }
      return pts;
    };
    std::map<std::size_t, std::vector<Point>> single, twice;
    std::set<std::size_t> rerouted;
    for (std::size_t e = 0, n = any(2, 12); e < n; ++e) {
      single[e] = route();
      twice[e] = any(0, 2) == 0 ? route() : single[e];
      if (any(0, 1) == 1) rerouted.insert(e);
    }
    std::set<std::size_t> before;
    const auto of = [](const std::map<std::size_t, std::vector<Point>>& d, std::size_t e) {
      int n = 0;
      for (const auto& [k, other] : d)
        if (k != e) n += crossingsAsBefore(d.at(e), other);
      return n;
    };
    for (const std::size_t e : rerouted)
      if (of(twice, e) - of(single, e) > 2) before.insert(e);
    ASSERT_EQ(SecondJog::costly(rerouted, single, twice), before) << "layout " << layout;
    picked += !before.empty();
  }
  EXPECT_GT(picked, 50) << "too few layouts with a costly edge to say much";
}

}  // namespace
