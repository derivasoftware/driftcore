#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iterator>
#include <map>
#include <random>
#include <set>
#include <utility>
#include <tuple>
#include <vector>

#include "drift/core/layout/Band.hpp"
#include "drift/core/layout/JogDraft.hpp"
#include "drift/core/layout/LegSpan.hpp"
#include "drift/core/layout/Point.hpp"
#include "drift/core/layout/Routing.hpp"
#include "drift/core/layout/SecondJog.hpp"

namespace {

using drift::core::layout::Band;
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

/// reroute as it was before DS-1101 sped it up, kept here as it was: every column of the drawing's width, each asked of
/// every box and every leg and jog. The routing's frames and width are worked out as SecondJog's constructor did.
bool rerouteAsBefore(const Routing& routing, int air, std::size_t edge, int f, int t, Point a, Point b, std::vector<Point>& pts,
                     std::vector<JogDraft>& jogs, std::multimap<int, LegSpan>& legs) {
  const auto& boxes = routing.boxes;
  std::vector<bool> leaf(boxes.size(), true);
  int minX = 0, maxX = 0;
  for (std::size_t k = 0; k < boxes.size(); ++k) {
    for (std::size_t m = 0; m < boxes.size() && leaf[k]; ++m) {
      const auto& o = boxes[k];
      const auto& r = boxes[m];
      if (m != k && r.w * r.h < o.w * o.h && o.x <= r.x && o.y <= r.y && r.x + r.w <= o.x + o.w && r.y + r.h <= o.y + o.h)
        leaf[k] = false;
    }
    minX = std::min(minX, boxes[k].x);
    maxX = std::max(maxX, boxes[k].x + boxes[k].w);
  }
  const auto blocks = [&](int ff, int tt, int x0, int x1, int y0, int y1, int pad) {
    if (x0 > x1) std::swap(x0, x1);
    for (int k = 0; k < static_cast<int>(boxes.size()); ++k) {
      const auto& r = boxes[k];
      if (k == ff || k == tt || !leaf[k] || r.w == 0) continue;
      if (r.x - pad <= x1 && x0 <= r.x + r.w + pad && r.y < y1 && y0 < r.y + r.h) return true;
    }
    return false;
  };
  const auto beside = [&](const std::multimap<int, LegSpan>& ls, std::size_t e, int x, int y0, int y1) {
    int n = 0;
    for (auto it = ls.lower_bound(x - air + 1); it != ls.end() && it->first < x + air; ++it)
      n += it->second.edge != e && it->second.y0 < y1 && y0 < it->second.y1;
    return n;
  };
  const bool downwards = a.y <= b.y;
  const Point top = downwards ? a : b;
  const Point bottom = downwards ? b : a;
  const auto first = routing.bands.find(downwards ? f : t);
  if (first == routing.bands.end() || first->second.bottom > bottom.y) return false;
  const Band upper = first->second;
  const Band* lower = nullptr;  // the gap closest above the lower end
  for (const auto& g : routing.bands)
    if (g.second.top >= upper.top && g.second.bottom <= bottom.y && (!lower || g.second.bottom > lower->bottom)) lower = &g.second;
  if (!lower || blocks(f, t, top.x, top.x, top.y, upper.top, -1) || blocks(f, t, bottom.x, bottom.x, lower->bottom, bottom.y, -1))
    return false;
  // the other edges' jogs and legs a path crosses, as far as the draft knows them: a flat piece runs in a band, an
  // upright one over a span of y
  struct Piece {
    bool flat;
    int x0, x1, y0, y1;  // flat: x0..x1 in the band y0..y1; upright: at x0 over y0..y1
  };
  const auto cost = [&](const std::vector<Piece>& path) {
    int n = 0;
    for (const Piece& p : path) {
      if (p.flat) {
        const int lo = std::min(p.x0, p.x1), hi = std::max(p.x0, p.x1);
        for (auto it = legs.upper_bound(lo); it != legs.end() && it->first < hi; ++it)
          n += it->second.edge != edge && it->second.y0 < p.y0 && p.y1 < it->second.y1;
      } else {
        for (const JogDraft& j : jogs)
          n += j.edge != edge && p.y0 <= j.bandTop && j.bandBottom <= p.y1 && std::min(j.fromX, j.toX) < p.x0 &&
               p.x0 < std::max(j.fromX, j.toX);
      }
    }
    return n;
  };
  int bestX = 0, bestCross = 0, bestRun = 0;
  bool found = false;
  for (int x = minX - 2; x <= maxX + 2; ++x) {
    if (blocks(f, t, x, x, upper.top, lower->bottom, 1) || beside(legs, edge, x, upper.top, lower->bottom) > 0) continue;
    if (blocks(f, t, top.x, x, upper.top, upper.bottom, -1) || blocks(f, t, x, bottom.x, lower->top, lower->bottom, -1)) continue;
    const int c = cost({{false, top.x, top.x, top.y, upper.top}, {true, top.x, x, upper.top, upper.bottom},
                        {false, x, x, upper.bottom, lower->top}, {true, x, bottom.x, lower->top, lower->bottom},
                        {false, bottom.x, bottom.x, lower->bottom, bottom.y}});
    const int run = std::abs(x - top.x) + std::abs(x - bottom.x);
    if (!found || c < bestCross || (c == bestCross && run < bestRun)) {
      found = true;
      bestX = x;
      bestCross = c;
      bestRun = run;
    }
  }
  if (!found) return false;
  jogs.erase(std::remove_if(jogs.begin(), jogs.end(), [&](const JogDraft& j) { return j.edge == edge; }), jogs.end());
  pts.clear();
  pts.push_back(top);
  const auto jog = [&](int fromX, int toX, const Band& g) {
    if (fromX == toX) return;
    jogs.push_back({edge, pts.size(), fromX, toX, g.top, g.bottom});
    pts.push_back({fromX, -1});
    pts.push_back({toX, -1});
  };
  jog(top.x, bestX, upper);
  jog(bestX, bottom.x, *lower);
  pts.push_back(bottom);
  if (!downwards) {
    std::reverse(pts.begin(), pts.end());
    for (JogDraft& j : jogs)
      if (j.edge == edge) j.index = pts.size() - 2 - j.index;
  }
  for (auto it = legs.begin(); it != legs.end();) it = it->second.edge == edge ? legs.erase(it) : std::next(it);
  for (const auto& [x, y0, y1] : {std::make_tuple(top.x, top.y, upper.top), std::make_tuple(bestX, upper.bottom, lower->top),
                                  std::make_tuple(bottom.x, lower->bottom, bottom.y)})
    if (y0 < y1) legs.insert({x, {edge, y0, y1}});
  return true;
}

/// reroute picks the column rerouteAsBefore picks, weighing every column (DS-1101: that
/// scan cost a drawing of a hundred classes 8 times its instruction budget). Generated layouts: rows of boxes, now and then a frame, an
/// edge down or up between two rows, other edges' legs and jogs about it; the oracle is reroute given every column.
TEST(TestSecondJog, TheFreeColumnsItWeighsPickTheColumnAScanOfEveryColumnPicks) {
  std::mt19937 rng(1101);
  const auto any = [&rng](int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(rng); };
  int took = 0;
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
    const Point a = down ? top : bottom, b = down ? bottom : top;
    std::vector<Point> pts1 = {a, b}, pts2 = {a, b};
    std::vector<JogDraft> jogs1 = jogs, jogs2 = jogs;
    std::multimap<int, LegSpan> legs1 = legs, legs2 = legs;
    const bool t1 = second.reroute(0, f, t, a, b, pts1, jogs1, legs1);
    const bool t2 = rerouteAsBefore(r, air, 0, f, t, a, b, pts2, jogs2, legs2);
    ASSERT_EQ(outcome(t1, pts1, jogs1, legs1), outcome(t2, pts2, jogs2, legs2)) << "layout " << layout;
    took += t1;
  }
  EXPECT_GT(took, 100) << "too few layouts rerouted to say much";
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

/// What passes said before DS-1101 indexed the boxes by x, kept here as it was: every box asked of every segment.
bool passesAsBefore(const Routing& routing, int f, int t, const std::vector<Point>& pts, const std::vector<JogDraft>& its) {
  const auto& boxes = routing.boxes;
  std::vector<bool> leaf(boxes.size(), true);
  for (std::size_t k = 0; k < boxes.size(); ++k)
    for (std::size_t m = 0; m < boxes.size() && leaf[k]; ++m) {
      const auto& o = boxes[k];
      const auto& r = boxes[m];
      if (m != k && r.w * r.h < o.w * o.h && o.x <= r.x && o.y <= r.y && r.x + r.w <= o.x + o.w && r.y + r.h <= o.y + o.h) leaf[k] = false;
    }
  const auto blocks = [&](int x0, int x1, int y0, int y1, int pad) {
    if (x0 > x1) std::swap(x0, x1);
    for (int k = 0; k < static_cast<int>(boxes.size()); ++k) {
      const auto& r = boxes[k];
      if (k == f || k == t || !leaf[k] || r.w == 0) continue;
      if (r.x - pad <= x1 && x0 <= r.x + r.w + pad && r.y < y1 && y0 < r.y + r.h) return true;
    }
    return false;
  };
  std::map<std::size_t, std::pair<int, int>> bandAt;
  for (const JogDraft& j : its) bandAt[j.index] = bandAt[j.index + 1] = {j.bandTop, j.bandBottom};
  const auto at = [&](std::size_t n) { return pts[n].y >= 0 ? std::make_pair(pts[n].y, pts[n].y) : bandAt[n]; };
  for (std::size_t k = 0; k + 1 < pts.size(); ++k) {
    const Point p = pts[k], q = pts[k + 1];
    const auto ps = at(k), qs = at(k + 1);
    if (p.x == q.x) {
      const int lo = ps.second <= qs.first ? ps.second : qs.second, hi = ps.second <= qs.first ? qs.first : ps.first;
      if (lo < hi && blocks(p.x, p.x, lo, hi, -1)) return true;
    } else if (blocks(std::min(p.x, q.x) + 1, std::max(p.x, q.x) - 1, ps.first, ps.second, -1)) {
      return true;
    }
  }
  return false;
}

/// passes says what it said asking every box (DS-1101): generated rows of boxes, some of no width, some frames, and
/// drafts straight down or with a jog in a gap; the oracle is passesAsBefore.
TEST(TestSecondJog, PassesSaysWhatAskingEveryBoxSaid) {
  std::mt19937 rng(1103);
  const auto any = [&rng](int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(rng); };
  int passed = 0, asked = 0;
  for (int layout = 0; layout < 200; ++layout) {
    Routing r;
    for (int row = 0; row < 4; ++row)
      for (int x = any(-60, 0); x < 600; x += any(1, 120)) {
        const int w = any(0, 6) == 0 ? 0 : any(1, 90);
        r.bands[static_cast<int>(r.boxes.size())] = {row * 120 + 40, row * 120 + 100};
        r.boxes.push_back({x, row * 120, w, 40});
        x += w;
        if (any(0, 9) == 0) r.boxes.push_back({x - any(0, 200), row * 120 - 10, any(50, 300), 60});  // maybe a frame
      }
    const SecondJog second(r, 2);
    for (int draft = 0; draft < 20; ++draft) {
      const int f = any(0, static_cast<int>(r.boxes.size()) - 1), t = any(0, static_cast<int>(r.boxes.size()) - 1);
      const Point a{any(-80, 680), any(0, 200)}, b{any(-80, 680), any(220, 480)};
      std::vector<Point> pts = {a, b};
      std::vector<JogDraft> its;
      if (any(0, 1) == 1) {
        const int band = 40 + 120 * any(0, 2);
        pts = {a, {a.x, -1}, {b.x, -1}, b};
        its = {{0, 1, a.x, b.x, band, band + 60}};
      }
      const bool before = passesAsBefore(r, f, t, pts, its);
      ASSERT_EQ(second.passes(f, t, pts, its), before) << "layout " << layout << " draft " << draft;
      passed += before;
      ++asked;
    }
  }
  EXPECT_GT(passed, asked / 10) << "too few drafts pass a box to say much";
  EXPECT_LT(passed, asked - asked / 10) << "too few drafts pass none to say much";
}

}  // namespace
