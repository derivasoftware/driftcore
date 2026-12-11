#include "drift/core/layout/SecondJog.hpp"

#include <algorithm>
#include <cstdlib>
#include <tuple>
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
}

bool SecondJog::blocks(int f, int t, int x0, int x1, int y0, int y1, int pad) const {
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

bool SecondJog::reroute(std::size_t edge, int f, int t, Point a, Point b, std::vector<Point>& pts, std::vector<JogDraft>& jogs,
                        std::multimap<int, LegSpan>& legs) const {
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
  for (int x = minX_ - 2; x <= maxX_ + 2; ++x) {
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

int SecondJog::crossings(const std::vector<Point>& a, const std::vector<Point>& b) {
  int n = 0;
  for (std::size_t p = 0; p + 1 < a.size(); ++p)
    for (std::size_t q = 0; q + 1 < b.size(); ++q)
      for (const auto& [h0, h1, v0, v1] : {std::make_tuple(a[p], a[p + 1], b[q], b[q + 1]), std::make_tuple(b[q], b[q + 1], a[p], a[p + 1])})
        n += h0.y == h1.y && v0.x == v1.x && std::min(h0.x, h1.x) < v0.x && v0.x < std::max(h0.x, h1.x) &&
             std::min(v0.y, v1.y) < h0.y && h0.y < std::max(v0.y, v1.y);
  return n;
}

std::set<std::size_t> SecondJog::costly(const std::set<std::size_t>& rerouted, const std::map<std::size_t, std::vector<Point>>& single,
                                        const std::map<std::size_t, std::vector<Point>>& twice) {
  const auto of = [](const std::map<std::size_t, std::vector<Point>>& d, std::size_t e) {
    int n = 0;
    for (const auto& [k, other] : d)
      if (k != e) n += crossings(d.at(e), other);
    return n;
  };
  std::set<std::size_t> out;
  for (const std::size_t e : rerouted)
    if (of(twice, e) - of(single, e) > kCap) out.insert(e);
  return out;
}

}  // namespace layout
}  // namespace core
}  // namespace drift
