#include "drift/core/layout/SecondJog.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iterator>
#include <limits>
#include <tuple>
#include <vector>
#include <utility>

namespace drift {
namespace core {
namespace layout {

SecondJog::SecondJog(const Routing& routing, int air) : routing_(routing), air_(air), leaf_(routing.boxes.size(), true) {
  const auto& boxes = routing.boxes;
  for (std::size_t k = 0; k < boxes.size(); ++k) {
    for (std::size_t m = 0; m < boxes.size() && leaf_[k]; ++m) {
      const Rect& o = boxes[k];
      const Rect& r = boxes[m];
      if (m != k && r.w * r.h < o.w * o.h && o.x <= r.x && o.y <= r.y && r.x + r.w <= o.x + o.w && r.y + r.h <= o.y + o.h)
        leaf_[k] = false;  // a frame round other boxes is no box a line must avoid
    }
    minX_ = std::min(minX_, boxes[k].x);
    maxX_ = std::max(maxX_, boxes[k].x + boxes[k].w);
  }
  for (int k = 0; k < static_cast<int>(boxes.size()); ++k)
    if (leaf_[k] && boxes[k].w != 0) {
      byX_.push_back(k);
      widest_ = std::max(widest_, boxes[k].w);
    }
  std::stable_sort(byX_.begin(), byX_.end(), [&boxes](int a, int b) { return boxes[a].x < boxes[b].x; });
}

bool SecondJog::blocks(int f, int t, int x0, int x1, int y0, int y1, int pad) const {
  if (x0 > x1) std::swap(x0, x1);
  // a box reaches x0..x1 only if r.x - pad <= x1 and x0 <= r.x + r.w + pad, so r.x >= x0 - pad - widest_: by x, only
  // those are looked at (DS-1101: passes asked every box of every segment of every edge)
  const auto& boxes = routing_.boxes;
  auto it = std::lower_bound(byX_.begin(), byX_.end(), x0 - pad - widest_, [&](int k, int x) { return boxes[k].x < x; });
  for (; it != byX_.end() && boxes[*it].x - pad <= x1; ++it) {
    const int k = *it;
    const Rect& r = boxes[k];
    if (k != f && k != t && x0 <= r.x + r.w + pad && r.y < y1 && y0 < r.y + r.h) return true;
  }
  return false;
}

bool SecondJog::blocksEvery(int f, int t, int x0, int x1, int y0, int y1, int pad) const {
  if (x0 > x1) std::swap(x0, x1);
  for (int k = 0; k < static_cast<int>(routing_.boxes.size()); ++k) {
    const Rect& r = routing_.boxes[k];
    if (k == f || k == t || !leaf_[k] || r.w == 0) continue;
    if (r.x - pad <= x1 && x0 <= r.x + r.w + pad && r.y < y1 && y0 < r.y + r.h) return true;
  }
  return false;
}

int SecondJog::beside(const std::multimap<int, LegSpan>& legs, std::size_t edge, int x, int y0, int y1) const {
  int n = 0;
  for (auto it = legs.lower_bound(x - air_ + 1); it != legs.end() && it->first < x + air_; ++it)
    n += it->second.edge != edge && it->second.y0 < y1 && y0 < it->second.y1;
  return n;
}

bool SecondJog::passes(int f, int t, const std::vector<Point>& pts, const std::vector<JogDraft>& its) const {
  std::map<std::size_t, std::pair<int, int>> bandAt;  // a jog's point: its band
  for (const JogDraft& j : its) bandAt[j.index] = bandAt[j.index + 1] = {j.bandTop, j.bandBottom};
  const auto at = [&](std::size_t n) { return pts[n].y >= 0 ? std::make_pair(pts[n].y, pts[n].y) : bandAt[n]; };
  for (std::size_t k = 0; k + 1 < pts.size(); ++k) {
    const Point p = pts[k], q = pts[k + 1];
    const auto ps = at(k), qs = at(k + 1);
    if (p.x == q.x) {
      const int lo = ps.second <= qs.first ? ps.second : qs.second, hi = ps.second <= qs.first ? qs.first : ps.first;
      if (lo < hi && blocks(f, t, p.x, p.x, lo, hi, -1)) return true;
    } else if (blocks(f, t, std::min(p.x, q.x) + 1, std::max(p.x, q.x) - 1, ps.first, ps.second, -1)) {
      return true;
    }
  }
  return false;
}

std::vector<std::pair<int, int>> SecondJog::freeRuns(int f, int t, Point top, Point bottom, const Band& upper,
                                                      const Band& lower) const {
  // the columns no box shuts, from one pass over the boxes; per column, blocks says the same (DS-1101: asking blocks of
  // every column took a drawing of a hundred classes 4 times its instruction budget)
  int lo = minX_ - 2, hi = maxX_ + 2;
  std::vector<std::pair<int, int>> shut;  // what blocks(x, x, upper.top, lower.bottom, 1) says of a box: r.x - 1 <= x <= r.x + r.w + 1
  for (int k = 0; k < static_cast<int>(routing_.boxes.size()); ++k) {
    const Rect& r = routing_.boxes[k];
    if (k == f || k == t || !leaf_[k] || r.w == 0) continue;
    // blocks(at..x, g, -1), at the end's column: r.x + 1 <= max(at, x) && min(at, x) <= r.x + r.w - 1
    for (const auto& [at, g] : {std::make_pair(top.x, upper), std::make_pair(bottom.x, lower)}) {
      if (!(r.y < g.bottom && g.top < r.y + r.h)) continue;
      const int from = r.x + 1, to = r.x + r.w - 1;
      if (from <= at && at <= to) return {};  // the box stands over the end's column: every column is shut
      if (at < from) hi = std::min(hi, from - 1);  // at <= to too: shut from `from` rightwards
      if (at > to) lo = std::max(lo, to + 1);      // at >= from too: shut up to `to`
    }
    if (r.y < lower.bottom && upper.top < r.y + r.h) shut.push_back({r.x - 1, r.x + r.w + 1});
  }
  std::sort(shut.begin(), shut.end());
  std::vector<std::pair<int, int>> pieces;  // the free runs of columns in lo..hi
  int x = lo;
  for (const auto& [s0, s1] : shut) {
    if (x > hi) break;
    if (s0 > x) pieces.push_back({x, std::min(s0 - 1, hi)});
    x = std::max(x, s1 + 1);
  }
  if (x <= hi) pieces.push_back({x, hi});
  return pieces;
}

std::vector<int> SecondJog::columnsIn(const std::vector<std::pair<int, int>>& pieces, const std::vector<int>& turns) {
  // where the rest of the weighing turns, as x grows (the first column of the new value):
  //   beside(x)                     key in [x - air + 1, x + air - 1]   key - air + 1, key + air
  //   cost, a flat piece at..x      key in (min, max)                   key, key + 1
  //   cost, the upright piece at x  min(fromX, toX) < x < max           min + 1, max
  //   the run |x - top.x| + |x - bottom.x| bends at top.x and bottom.x
  // Between two of these, in a free run, a column's weight is the same but for its run, least at an end of the stretch
  // or at a bend; so these, either side, and the runs' ends hold the column a scan of every column picks.
  std::vector<int> marks;  // either side of every turn: a stretch's last column and the next one's first; only those
  for (const int b : turns)  // inside the runs are weighed, so only those are kept and sorted
    for (const int m : {b - 1, b}) {
      const auto run = std::upper_bound(pieces.begin(), pieces.end(), std::make_pair(m, std::numeric_limits<int>::max()));
      if (run != pieces.begin() && std::prev(run)->first < m && m < std::prev(run)->second) marks.push_back(m);
    }
  std::sort(marks.begin(), marks.end());
  std::vector<int> out;
  for (const auto& [p0, p1] : pieces) {
    out.push_back(p0);
    for (auto it = std::upper_bound(marks.begin(), marks.end(), p0); it != marks.end() && *it < p1; ++it)
      if (out.back() != *it) out.push_back(*it);
    if (p1 != p0) out.push_back(p1);
  }
  return out;
}

bool SecondJog::reroute(std::size_t edge, int f, int t, Point a, Point b, std::vector<Point>& pts, std::vector<JogDraft>& jogs,
                        std::multimap<int, LegSpan>& legs) const {
  return weigh(edge, f, t, a, b, pts, jogs, legs, nullptr);
}

bool SecondJog::reroute(std::size_t edge, int f, int t, Point a, Point b, std::vector<Point>& pts, std::vector<JogDraft>& jogs,
                        std::multimap<int, LegSpan>& legs, const std::vector<int>& xs) const {
  return weigh(edge, f, t, a, b, pts, jogs, legs, &xs);
}

bool SecondJog::weigh(std::size_t edge, int f, int t, Point a, Point b, std::vector<Point>& pts, std::vector<JogDraft>& jogs,
                      std::multimap<int, LegSpan>& legs, const std::vector<int>* xs) const {
  const bool downwards = a.y <= b.y;
  const Point top = downwards ? a : b;
  const Point bottom = downwards ? b : a;
  const auto first = routing_.bands.find(downwards ? f : t);
  if (first == routing_.bands.end() || first->second.bottom > bottom.y) return false;
  const Band upper = first->second;
  const Band* lower = nullptr;  // the gap closest above the lower end
  for (const auto& g : routing_.bands)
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
  const auto consider = [&](int x, int c) {
    const int run = std::abs(x - top.x) + std::abs(x - bottom.x);
    if (!found || c < bestCross || (c == bestCross && run < bestRun)) {
      found = true;
      bestX = x;
      bestCross = c;
      bestRun = run;
    }
  };
  if (xs) {  // the given columns, one by one, each asked of blocks, beside and cost: the oracle a test holds reroute to
    for (const int x : *xs) {
      if (blocksEvery(f, t, x, x, upper.top, lower->bottom, 1) || beside(legs, edge, x, upper.top, lower->bottom) > 0) continue;
      if (blocksEvery(f, t, top.x, x, upper.top, upper.bottom, -1) || blocksEvery(f, t, x, bottom.x, lower->top, lower->bottom, -1))
        continue;
      consider(x, cost({{false, top.x, top.x, top.y, upper.top}, {true, top.x, x, upper.top, upper.bottom},
                        {false, x, x, upper.bottom, lower->top}, {true, x, bottom.x, lower->top, lower->bottom},
                        {false, bottom.x, bottom.x, lower->bottom, bottom.y}}));
    }
  } else {
    // the same weighing, each term's legs and jogs picked once by their rows (DS-1101: walking every leg and jog for
    // every column took a drawing of a hundred classes twice its instruction budget). Keys come sorted from legs.
    const std::vector<std::pair<int, int>> unshut = freeRuns(f, t, top, bottom, upper, *lower);
    if (unshut.empty()) return false;
    std::vector<int> near;    // beside: legs of other edges over (upper.top, lower.bottom)
    std::vector<int> overUp;  // cost, the flat piece in upper: legs that run over the whole band
    std::vector<int> overLo;  // cost, the flat piece in lower
    // only legs within air of a free column, or between it and an end's column, can count: their keys bound the walk
    const int from = std::min({unshut.front().first, top.x, bottom.x}) - air_;
    const int to = std::max({unshut.back().second, top.x, bottom.x}) + air_;
    for (auto it = legs.lower_bound(from); it != legs.end() && it->first <= to; ++it) {
      const auto& [k, l] = *it;
      if (l.edge == edge) continue;
      if (l.y0 < lower->bottom && upper.top < l.y1) near.push_back(k);
      if (l.y0 < upper.top && upper.bottom < l.y1) overUp.push_back(k);
      if (l.y0 < lower->top && lower->bottom < l.y1) overLo.push_back(k);
    }
    int ends = 0;                       // cost, the upright pieces at the ends: the same for every column
    std::vector<int> acrossLo, acrossHi;  // cost, the upright piece at x: jogs in a band between the two gaps, lo < x < hi
    for (const JogDraft& j : jogs) {
      if (j.edge == edge) continue;
      const int lo = std::min(j.fromX, j.toX), hi = std::max(j.fromX, j.toX);
      ends += top.y <= j.bandTop && j.bandBottom <= upper.top && lo < top.x && top.x < hi;
      ends += lower->bottom <= j.bandTop && j.bandBottom <= bottom.y && lo < bottom.x && bottom.x < hi;
      if (upper.bottom <= j.bandTop && j.bandBottom <= lower->top && lo < hi) acrossLo.push_back(lo), acrossHi.push_back(hi);
    }
    std::sort(acrossLo.begin(), acrossLo.end());
    std::sort(acrossHi.begin(), acrossHi.end());
    // beside: a column within air of a leg in `near` is never weighed, so each such leg shuts [k - air + 1, k + air - 1]
    // of the free runs; `near` is sorted, so one merge takes them out
    std::vector<std::pair<int, int>> runs;
    std::size_t n = 0;
    for (const auto& [p0, p1] : unshut) {
      while (n < near.size() && near[n] + air_ - 1 < p0) ++n;
      int x = p0;
      for (std::size_t m = n; m < near.size() && near[m] - air_ + 1 <= p1 && x <= p1; ++m) {
        const int s0 = near[m] - air_ + 1, s1 = near[m] + air_ - 1;
        if (s0 > s1) continue;  // no air: no leg is beside a column
        if (s0 > x) runs.push_back({x, s0 - 1});
        x = std::max(x, s1 + 1);
      }
      if (x <= p1) runs.push_back({x, p1});
    }
    if (runs.empty()) return false;
    const auto inside = [](const std::vector<int>& keys, int lo, int hi) {  // keys in (lo, hi)
      if (lo >= hi) return 0;
      return static_cast<int>(std::lower_bound(keys.begin(), keys.end(), hi) - std::upper_bound(keys.begin(), keys.end(), lo));
    };
    const auto below = [](const std::vector<int>& keys, int x) {  // keys < x
      return static_cast<int>(std::lower_bound(keys.begin(), keys.end(), x) - keys.begin());
    };
    std::vector<int> turns = {top.x, top.x + 1, bottom.x, bottom.x + 1};  // where a term turns, as columnsIn says
    for (const int k : overUp) turns.insert(turns.end(), {k, k + 1});
    for (const int k : overLo) turns.insert(turns.end(), {k, k + 1});
    for (const int lo : acrossLo) turns.push_back(lo + 1);
    for (const int hi : acrossHi) turns.push_back(hi);
    for (const int x : columnsIn(runs, turns)) {
      // the jogs with lo < x < hi: those with lo < x, less those with hi <= x (each of which has lo < hi <= x)
      const int across = below(acrossLo, x) - below(acrossHi, x + 1);
      consider(x, ends + inside(overUp, std::min(top.x, x), std::max(top.x, x)) +
                      inside(overLo, std::min(x, bottom.x), std::max(x, bottom.x)) + across);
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

namespace {

/// A route as crossings count it: its flat segments (y, x0 < x1) and its upright ones (x, y0 < y1). A segment of no
/// length or aslant crosses nothing, so it is left out.
struct Lines {
  std::vector<std::array<int, 3>> flat, upright;
};

Lines linesOf(const std::vector<Point>& pts) {
  Lines l;
  for (std::size_t k = 0; k + 1 < pts.size(); ++k) {
    const Point p = pts[k], q = pts[k + 1];
    if (p.y == q.y && p.x != q.x) l.flat.push_back({p.y, std::min(p.x, q.x), std::max(p.x, q.x)});
    if (p.x == q.x && p.y != q.y) l.upright.push_back({p.x, std::min(p.y, q.y), std::max(p.y, q.y)});
  }
  return l;
}

/// Every route's segments of one set, the flat ones sorted by y and the upright ones by x, each with its edge.
struct Segments {
  struct Segment {
    int at, from, to;  // flat: y, x0 < x1; upright: x, y0 < y1
    std::size_t edge;
    bool operator<(const Segment& o) const { return at < o.at; }
  };
  std::vector<Segment> flat, upright;
  std::map<std::size_t, Lines> lines;

  explicit Segments(const std::map<std::size_t, std::vector<Point>>& routes) {
    for (const auto& [e, pts] : routes) {
      const Lines& l = lines.emplace(e, linesOf(pts)).first->second;
      for (const auto& [y, x0, x1] : l.flat) flat.push_back({y, x0, x1, e});
      for (const auto& [x, y0, y1] : l.upright) upright.push_back({x, y0, y1, e});
    }
    std::sort(flat.begin(), flat.end());
    std::sort(upright.begin(), upright.end());
  }

  /// How many times edge e's route crosses the others: a flat segment of one across an upright of the other, strictly
  /// inside both. An upright crosses a flat segment only if its x lies strictly within the flat one's, and the other
  /// way round, so only those are looked at.
  int of(std::size_t e) const {
    int n = 0;
    const Lines& mine = lines.at(e);
    const auto within = [](const std::vector<Segment>& sorted, int lo, int hi) {
      return std::make_pair(std::upper_bound(sorted.begin(), sorted.end(), Segment{lo, 0, 0, 0}),
                            std::lower_bound(sorted.begin(), sorted.end(), Segment{hi, 0, 0, 0}));
    };
    for (const auto& [y, x0, x1] : mine.flat)
      for (auto [it, end] = within(upright, x0, x1); it < end; ++it) n += it->edge != e && it->from < y && y < it->to;
    for (const auto& [x, y0, y1] : mine.upright)
      for (auto [it, end] = within(flat, y0, y1); it < end; ++it) n += it->edge != e && it->from < x && x < it->to;
    return n;
  }
};

}  // namespace

std::set<std::size_t> SecondJog::costly(const std::set<std::size_t>& rerouted, const std::map<std::size_t, std::vector<Point>>& single,
                                        const std::map<std::size_t, std::vector<Point>>& twice) {
  // every route's segments once, sorted, not every pair of routes (DS-1101: pair by pair, costly took 78M instructions
  // on a drawing of a hundred classes)
  const Segments one(single), two(twice);
  std::set<std::size_t> out;
  for (const std::size_t e : rerouted)
    if (two.of(e) - one.of(e) > kCap) out.insert(e);
  return out;
}

}  // namespace layout
}  // namespace core
}  // namespace drift
