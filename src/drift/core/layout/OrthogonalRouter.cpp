#include "drift/core/layout/OrthogonalRouter.hpp"


#include <algorithm>
#include <set>
#include <utility>

#include "drift/core/layout/JogDraft.hpp"
#include "drift/core/layout/JogRows.hpp"
#include "drift/core/layout/LegSpan.hpp"
#include "drift/core/layout/Point.hpp"
#include "drift/core/layout/SecondJog.hpp"

namespace drift {
namespace core {
namespace layout {

OrthogonalRouter::OrthogonalRouter(const Spacing& spacing) : spacing_(spacing) {}

std::map<std::size_t, Route> OrthogonalRouter::route(const Routing& routing) const {
  const Spacing& S = spacing_;
  std::map<size_t, std::vector<Point>> out;
  struct End {
    size_t edge;
    bool from;
    int side;   // 0 top, 1 bottom, 2 left, 3 right
    int other;  // the coordinate of the opposite end, to sort anchors
  };

  std::map<int, std::vector<End>> ends;
  std::vector<std::pair<int, int>> pairs(routing.ends.size(), {-1, -1});
  std::vector<bool> verticalEdge(routing.ends.size(), true);
  std::vector<bool> under(routing.ends.size(), false);
  for (size_t i = 0; i < routing.ends.size(); ++i) {
    const int f = routing.ends[i].first;
    const int t = routing.ends[i].second;
    if (f < 0 || t < 0 || f == t) continue;
    const Rect& a = routing.boxes[f];
    const Rect& b = routing.boxes[t];
    pairs[i] = {f, t};
    const auto way = routing.ways.find(i);
    const int firstX = way == routing.ways.end() ? b.x + b.w / 2 : way->second.front().x;
    const int lastX = way == routing.ways.end() ? a.x + a.w / 2 : way->second.back().x;
    if (routing.outside.count(i) && blocked(routing.boxes, f, t)) {
      // an edge that orders no layer, between two boxes of one row with another between them: round underneath (DS-525)
      under[i] = true;
      ends[f].push_back({i, true, 1, b.x + b.w / 2});
      ends[t].push_back({i, false, 1, a.x + a.w / 2});
    } else if (b.y + b.h <= a.y) {
      ends[f].push_back({i, true, 0, way == routing.ways.end() ? firstX : way->second.back().x});
      ends[t].push_back({i, false, 1, way == routing.ways.end() ? lastX : way->second.front().x});
    } else if (a.y + a.h <= b.y) {
      ends[f].push_back({i, true, 1, firstX});
      ends[t].push_back({i, false, 0, lastX});
    } else if (b.x + b.w / 2 >= a.x + a.w / 2) {
      verticalEdge[i] = false;
      ends[f].push_back({i, true, 3, b.y + b.h / 2});
      ends[t].push_back({i, false, 2, a.y + a.h / 2});
    } else {
      verticalEdge[i] = false;
      ends[f].push_back({i, true, 2, b.y + b.h / 2});
      ends[t].push_back({i, false, 3, a.y + a.h / 2});
    }
  }
  // a relation of a box with itself: out by its right side and back, one nested inside the other
  std::map<int, int> loops, many, nth;  // by box: how far its loops reach, how many it has, which is next
  for (const auto& e : routing.ends)
    if (e.first >= 0 && e.first == e.second) ++many[e.first];
  for (size_t i = 0; i < routing.ends.size(); ++i) {
    const int f = routing.ends[i].first;
    const int t = routing.ends[i].second;
    if (f < 0 || t < 0 || f != t) continue;
    const Rect& r = routing.boxes[f];
    const int reach = loops[f] + 3 * S.lane;
    loops[f] = reach + (i < routing.rooms.size() ? routing.rooms[i] : 0);  // the next one goes round its label
    // each at a height of its own, the outer ones wider: a tip at an end belongs to one loop
    const int in = r.h * (many[f] - nth[f]++) / (2 * (many[f] + 1));
    const int top = r.y + in;
    // on the box, however few lines it has; several are off its corners too
    const int bottom = r.y + r.h - (many[f] > 1 ? in + 1 : std::max(1, in));
    out[i] = {{r.x + r.w, top}, {r.x + r.w + reach, top}, {r.x + r.w + reach, bottom}, {r.x + r.w, bottom}};
  }
  std::map<std::pair<size_t, bool>, Point> anchors;
  for (auto& pair : ends) {
    const Rect& r = routing.boxes[pair.first];
    for (int side = 0; side < 4; ++side) {
      std::vector<End*> here;
      for (End& e : pair.second) {
        if (e.side == side) here.push_back(&e);
      }
      std::stable_sort(here.begin(), here.end(), [](const End* a, const End* b) { return a->other < b->other; });
      const int span = side < 2 ? r.w : r.h;
      const int count = static_cast<int>(here.size());
      for (int k = 0; k < count; ++k) {
        const int along = span * (k + 1) / (count + 1);
        Point p;
        if (side == 0) p = {r.x + along, r.y};
        if (side == 1) p = {r.x + along, r.y + r.h};
        if (side == 2) p = {r.x, r.y + along};
        if (side == 3) p = {r.x + r.w, r.y + along};
        anchors[{here[k]->edge, here[k]->from}] = p;
      }
    }
  }
  // every horizontal jog is a lane request in a band (the gap between two layers): the
  // band is keyed by its bottom edge (the top of the lower node), and the jogs of one band
  // get distinct rows, ordered by where they come from, so they neither pile up nor cross
  using Jog = JogDraft;
  std::vector<Jog> jogs;
  std::map<size_t, std::vector<Point>> drafts;  // polylines with the jog rows still unset (y = -1 marks a jog)
  // DS-1086: every edge's vertical legs, by x, as far as they surely run before their jog rows are placed (a leg
  // that ends at a jog is taken to the near side of its band), for a moved jog not to lay a leg along another edge's
  using Leg = LegSpan;
  std::multimap<int, Leg> legs;
  const int air = JogRows::air(S.lane);
  const auto legsOf = [&](size_t e, const std::vector<Point>& pts, const std::vector<Jog>& its) {
    std::map<size_t, std::pair<int, int>> bandAt;
    for (const Jog& j : its) bandAt[j.index] = bandAt[j.index + 1] = {j.bandTop, j.bandBottom};
    const auto span = [&](size_t k) { return pts[k].y >= 0 ? std::make_pair(pts[k].y, pts[k].y) : bandAt[k]; };
    for (size_t k = 0; k + 1 < pts.size(); ++k) {
      if (pts[k].x != pts[k + 1].x) continue;
      const auto p = span(k), q = span(k + 1);
      const int lo = p.second <= q.first ? p.second : q.second, hi = p.second <= q.first ? q.first : p.first;
      if (lo < hi) legs.insert({pts[k].x, {e, lo, hi}});
    }
  };
  // how many legs of other edges run within air of x over (y0, y1)
  const auto beside = [&](size_t e, int x, int y0, int y1) {
    int n = 0;
    for (auto it = legs.lower_bound(x - air + 1); it != legs.end() && it->first < x + air; ++it)
      n += it->second.edge != e && it->second.y0 < y1 && y0 < it->second.y1;
    return n;
  };
  const auto draftAll = [&](bool choose) {
    jogs.clear();
    drafts.clear();
    for (size_t i = 0; i < routing.ends.size(); ++i) {
      if (pairs[i].first < 0) continue;
      const Point a = anchors[{i, true}];
      const Point b = anchors[{i, false}];
      std::vector<Point> pts;
      const auto way = routing.ways.find(i);
      auto jog = [&](int fromX, int toX, int bandTop, int bandBottom) {
        if (fromX == toX) return;
        jogs.push_back({i, pts.size(), fromX, toX, bandTop, bandBottom});
        pts.push_back({fromX, -1});
        pts.push_back({toX, -1});
      };
      // the first jog lives in the gap under the upper node's layer; later ones under each dummy's layer
      const int upperNode = a.y <= b.y ? pairs[i].first : pairs[i].second;
      const auto band = routing.bands.find(upperNode);
      if (under[i]) {  // down from the one, along the gap under their row, up into the other
        const auto below = routing.bands.find(pairs[i].first);
        pts.push_back(a);
        if (below != routing.bands.end()) jog(a.x, b.x, below->second.top, below->second.bottom);
        pts.push_back(b);
      } else if (way != routing.ways.end() && verticalEdge[i]) {
        const bool downwards = a.y <= b.y;
        const Point top = downwards ? a : b;
        const Point bottom = downwards ? b : a;
        pts.push_back(top);
        int prevX = top.x;
        int bandTop = band != routing.bands.end() ? band->second.top : top.y;
        int bandBottom = band != routing.bands.end() ? band->second.bottom : way->second.front().top;
        for (const Waypoint& w : way->second) {
          jog(prevX, w.x, bandTop, bandBottom);
          prevX = w.x;
          bandTop = w.bottom;
          bandBottom = w.bottom + w.gapBelow;
        }
        jog(prevX, bottom.x, bandTop, bandBottom);
        pts.push_back(bottom);
        if (!downwards) {
          std::reverse(pts.begin(), pts.end());
          for (Jog& j : jogs) {
            if (j.edge == i) j.index = pts.size() - 2 - j.index;
          }
        }
      } else if (verticalEdge[i]) {
        // no waypoints: an edge across containers, or between adjacent layers; its jog
        // goes right under the upper end, never spread over whatever lies between
        const bool downwards = a.y <= b.y;
        const Point top = downwards ? a : b;
        const Point bottom = downwards ? b : a;
        pts.push_back(top);
        int jogTop = top.y, jogBottom = std::min(bottom.y, top.y + 2 * S.gapY);
        if (band != routing.bands.end() && band->second.bottom <= bottom.y) {
          jogTop = band->second.top;
          jogBottom = band->second.bottom;
          // DS-1086: of the gaps between its ends, the one where its two legs and its jog pass the fewest boxes; the
          // gap under the upper end when none passes fewer. An edge across containers no longer drops through the
          // boxes above its lower end
          // a gap wins only by passing fewer boxes with its legs beside no more of other edges' legs than today's
          const auto near = [&](int t0, int t1) { return beside(i, top.x, top.y, t0) + beside(i, bottom.x, t1, bottom.y); };
          int least = crossed(routing, pairs[i].first, pairs[i].second, top, bottom, jogTop, jogBottom);
          const int nearToday = near(jogTop, jogBottom);
          const int todayTop = jogTop, todayBottom = jogBottom;
          for (const auto& other : routing.bands) {
            const Band& g = other.second;
            if (!choose || least == 0) break;
            if (g.top < band->second.top || g.bottom > bottom.y || (g.top == jogTop && g.bottom == jogBottom)) continue;
            const int n = crossed(routing, pairs[i].first, pairs[i].second, top, bottom, g.top, g.bottom);
            if (n < least && near(g.top, g.bottom) <= nearToday) {
              least = n;
              jogTop = g.top;
              jogBottom = g.bottom;
            }
          }
          if (jogTop != todayTop || jogBottom != todayBottom) {  // its legs move: the others see them where they are
            for (const int x : {top.x, bottom.x})
              for (auto it = legs.lower_bound(x); it != legs.end() && it->first == x;)
                it = it->second.edge == i ? legs.erase(it) : std::next(it);
            const auto add = [&](int x, int y0, int y1) {
              if (y0 < y1) legs.insert({x, {i, y0, y1}});
            };
            add(top.x, top.y, jogTop);
            add(bottom.x, jogBottom, bottom.y);
          }
        }
        jog(top.x, bottom.x, jogTop, jogBottom);
        pts.push_back(bottom);
        if (!downwards) {
          std::reverse(pts.begin(), pts.end());
          for (Jog& j : jogs) {
            if (j.edge == i) j.index = pts.size() - 2 - j.index;
          }
        }
      } else {
        if (a.y == b.y) {
          pts = {a, b};
        } else {
          const int midX = (a.x + b.x) / 2;
          pts = {a, {midX, a.y}, {midX, b.y}, b};
        }
      }
      drafts[i] = pts;
    }
  };
  draftAll(false);
  for (const auto& d : drafts) {
    std::vector<Jog> its;
    for (const Jog& j : jogs)
      if (j.edge == d.first) its.push_back(j);
    legsOf(d.first, d.second, its);
  }
  draftAll(true);
  // DS-1101: an edge whose draft still passes a box goes round it by a second jog (SecondJog)
  const auto single = drafts;  // the one-jog routes, for an edge whose second jog adds more crossings than the cap
  const auto singleJogs = jogs;
  std::set<size_t> rerouted;
  const SecondJog second(routing, air);
  for (auto& d : drafts) {
    const size_t i = d.first;
    if (!verticalEdge[i] || under[i] || pairs[i].first < 0) continue;
    std::vector<Jog> its;
    for (const Jog& j : jogs)
      if (j.edge == i) its.push_back(j);
    if (!second.passes(pairs[i].first, pairs[i].second, d.second, its)) continue;
    if (second.reroute(i, pairs[i].first, pairs[i].second, anchors[{i, true}], anchors[{i, false}], d.second, jogs, legs))
      rerouted.insert(i);
  }
  // lanes: group the jogs by band; jogs that do not overlap share a row, as the spacing's JogPacking says (DS-352,
  // REQ-01500-1), the rows spread over the band, the first at its top
  const auto placeRows = [&](std::map<size_t, std::vector<Point>>& lines, std::vector<Jog>& its) {
  std::map<std::pair<int, int>, std::vector<Jog*>> bands;
  for (Jog& j : its) bands[{j.bandTop, j.bandBottom}].push_back(&j);
  for (auto& band : bands) {
    const std::vector<Jog*>& list = band.second;
    std::vector<JogRun> runs;  // from the upper end to the lower: a polyline is drafted top to bottom
    for (const Jog* j : list) runs.push_back({j->fromX, j->toX, std::min(j->fromX, j->toX), std::max(j->fromX, j->toX)});
    std::vector<int> row;
    if (S.jogPacking == JogPacking::PerDirection) {
      row = JogRows::directed(runs, JogRows::air(S.lane));
    } else {
      std::vector<std::pair<int, int>> spans;
      for (const JogRun& r : runs) spans.emplace_back(r.left, r.right);
      row = JogRows::pack(spans, JogRows::air(S.lane));
    }
    const int n = row.empty() ? 0 : *std::max_element(row.begin(), row.end()) + 1;
    const int top = band.first.first, bottom = band.first.second;
    for (size_t k = 0; k < list.size(); ++k) {
      const int y = top + (bottom - top) * (row[k] + 1) / (n + 1);
      std::vector<Point>& pts = lines[list[k]->edge];
      pts[list[k]->index].y = y;
      pts[list[k]->index + 1].y = y;
    }
  }
  };
  // DS-1101: a rerouted edge whose second jog adds more crossings than the cap, every row set, keeps its one jog
  bool placed = false;
  if (!rerouted.empty()) {
    const auto withRows = [&](std::map<size_t, std::vector<Point>> d, std::vector<Jog> j) {
      placeRows(d, j);
      return d;
    };
    std::map<size_t, std::vector<Point>> twice = withRows(drafts, jogs);
    const std::set<size_t> costly = SecondJog::costly(rerouted, withRows(single, singleJogs), twice);
    for (const size_t e : costly) {
      drafts[e] = single.at(e);
      jogs.erase(std::remove_if(jogs.begin(), jogs.end(), [&](const Jog& j) { return j.edge == e; }), jogs.end());
      for (const Jog& j : singleJogs)
        if (j.edge == e) jogs.push_back(j);
    }
    if (costly.empty()) {  // the rows just placed are the ones placing them again would give
      drafts = std::move(twice);
      placed = true;
    }
  }
  if (!placed) placeRows(drafts, jogs);
  for (auto& d : drafts) out[d.first] = d.second;
  std::map<std::size_t, Route> routes;  // the corners in whole units, carried exactly by doubles
  for (const auto& r : out) {
    Route& to = routes[r.first];
    for (const Point& p : r.second) to.points.push_back({static_cast<double>(p.x), static_cast<double>(p.y)});
  }
  return routes;
}

int OrthogonalRouter::crossed(const Routing& routing, int f, int t, Point top, Point bottom, int jogTop, int jogBottom) {
  const auto encloses = [](const Rect& r, Point p) { return r.x <= p.x && p.x <= r.x + r.w && r.y <= p.y && p.y <= r.y + r.h; };
  // a box an upright at x crosses between y0 and y1, or a band [y0, y1] from x0 to x1 overlaps
  const auto across = [](const Rect& r, int x0, int x1, int y0, int y1) {
    return r.x < std::max(x0, x1) + (x0 == x1) && std::min(x0, x1) < r.x + r.w && r.y < y1 && y0 < r.y + r.h;
  };
  int n = 0;
  for (int k = 0; k < static_cast<int>(routing.boxes.size()); ++k) {
    const Rect& r = routing.boxes[k];
    if (k == f || k == t || encloses(r, top) || encloses(r, bottom)) continue;  // its ends, and a frame round one
    n += across(r, top.x, top.x, top.y, jogTop) + across(r, bottom.x, bottom.x, jogBottom, bottom.y) +
         (top.x != bottom.x && across(r, top.x, bottom.x, jogTop, jogBottom));
  }
  return n;
}

bool OrthogonalRouter::blocked(const std::vector<Rect>& boxes, int f, int t) {
  const Rect& a = boxes[f];
  const Rect& b = boxes[t];
  if (a.y >= b.y + b.h || b.y >= a.y + a.h) return false;  // not in one row
  const int left = std::min(a.x + a.w, b.x + b.w), right = std::max(a.x, b.x);
  for (int k = 0; k < static_cast<int>(boxes.size()); ++k) {
    const Rect& r = boxes[k];
    if (k == f || k == t || r.w == 0) continue;
    if (r.x < right && r.x + r.w > left && r.y < a.y + a.h && r.y + r.h > a.y) return true;
  }
  return false;
}

}  // namespace layout
}  // namespace core
}  // namespace drift
