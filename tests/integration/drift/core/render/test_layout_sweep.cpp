// @verifies VER-00364-1
#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"

namespace {

namespace render = drift::core::render;

/// What 200 generated class diagrams look like once placed (DCD-19, DS-867): the same documents every run (a fixed
/// seed, 3 to 24 boxes, up to 3 containers, 1.3 edges per box), placed by render::Layout in the SVG metrics.
struct Sweep {
  int documents = 0, edges = 0;
  int overlap = 0;   // two boxes, neither holding the other, that share area
  int escaped = 0;   // a box not inside the container that holds it
  int unrouted = 0;  // an edge between two placed boxes that got no route
  int through = 0;   // an edge whose route crosses the inside of a box that is neither of its ends nor around one
  std::string firstThrough;
};

class Generator {
 public:
  std::uint32_t next(std::uint32_t below) {
    state_ = state_ * 1664525u + 1013904223u;
    return (state_ >> 8) % below;
  }

 private:
  std::uint32_t state_ = 20261203u;
};

bool shares(const render::Rect& a, const render::Rect& b) {
  return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}
bool inside(const render::Rect& in, const render::Rect& out) {
  return in.x >= out.x && in.y >= out.y && in.x + in.w <= out.x + out.w && in.y + in.h <= out.y + out.h;
}
/// Whether the segment p-q passes through the inside of r, two units in from its border (Liang-Barsky).
bool crosses(render::Point p, render::Point q, const render::Rect& r) {
  const double x0 = r.x + 2, y0 = r.y + 2, x1 = r.x + r.w - 2, y1 = r.y + r.h - 2;
  if (x1 <= x0 || y1 <= y0) return false;
  double t0 = 0, t1 = 1;
  const double dx = q.x - p.x, dy = q.y - p.y;
  const double ps[4] = {-dx, dx, -dy, dy};
  const double qs[4] = {p.x - x0, x1 - p.x, p.y - y0, y1 - p.y};
  for (int i = 0; i < 4; ++i) {
    if (ps[i] == 0) {
      if (qs[i] < 0) return false;
    } else {
      const double t = qs[i] / ps[i];
      if (ps[i] < 0)
        t0 = std::max(t0, t);
      else
        t1 = std::min(t1, t);
    }
  }
  return t0 < t1;
}

const Sweep& sweep() {
  static const Sweep result = [] {
    Sweep s;
    Generator g;
    const drift::core::theme::Theme theme;
    const render::Metrics metrics = render::Metrics::svg(theme.measures(drift::core::theme::Sink::svg));
    const render::Layout layout(metrics, sketch::notation());
    const char* kinds[] = {"inheritance", "association", "dependency", "composition"};
    for (int d = 0; d < 200; ++d, ++s.documents) {
      render::IrDocument doc;
      doc.kind = "class";
      const int boxes = 3 + static_cast<int>(g.next(22));
      const int containers = static_cast<int>(g.next(4));
      for (int c = 0; c < containers; ++c) {
        render::IrNode n;
        n.id = "c" + std::to_string(c), n.kind = "container", n.label = "group " + std::to_string(c);
        if (c > 0 && g.next(4) == 0) n.parent = "c" + std::to_string(g.next(c));
        doc.nodes.push_back(n);
      }
      for (int b = 0; b < boxes; ++b) {
        render::IrNode n;
        n.id = "b" + std::to_string(b), n.kind = "box", n.label = std::string(3 + g.next(18), 'x');
        if (containers > 0 && g.next(3) != 0) n.parent = "c" + std::to_string(g.next(containers));
        if (g.next(3) == 0) {
          n.sections.push_back(std::vector<std::string>{"+ a: int", "+ run(input: Text) -> Result"});
          n.sectionKinds.push_back("fields");
        }
        doc.nodes.push_back(n);
      }
      for (int e = 0; e < boxes * 13 / 10; ++e) {
        const int f = static_cast<int>(g.next(boxes)), t = static_cast<int>(g.next(boxes));
        if (f == t) continue;
        doc.edges.push_back(render::IrEdge::between("b" + std::to_string(f), "b" + std::to_string(t), kinds[g.next(4)]));
      }
      s.edges += static_cast<int>(doc.edges.size());

      const render::LayoutResult r = layout.place(doc, 0);
      std::map<std::string, const render::IrNode*> node;
      for (const auto& n : doc.nodes) node[n.id] = &n;
      std::map<std::string, render::Rect> rect;
      for (const auto& p : r.placed) rect[p.node->id] = p.rect;
      const auto holds = [&](const std::string& outer, std::string inner) {  // outer is inner or around it
        for (;;) {
          if (inner == outer) return true;
          if (node.at(inner)->parent.empty()) return false;
          inner = node.at(inner)->parent;
        }
      };
      for (auto i = rect.begin(); i != rect.end(); ++i) {
        for (auto j = std::next(i); j != rect.end(); ++j)
          if (!holds(i->first, j->first) && !holds(j->first, i->first) && shares(i->second, j->second)) ++s.overlap;
        const std::string& up = node.at(i->first)->parent;
        if (!up.empty() && rect.count(up) && !inside(i->second, rect.at(up))) ++s.escaped;
      }
      for (std::size_t e = 0; e < doc.edges.size(); ++e) {
        const auto route = r.routes.find(e);
        if (route == r.routes.end()) {
          ++s.unrouted;
          continue;
        }
        const auto& pts = route->second.points;
        bool through = false;
        for (const auto& [id, box] : rect) {
          if (through || holds(id, doc.edges[e].from) || holds(id, doc.edges[e].to)) continue;
          for (std::size_t k = 0; k + 1 < pts.size() && !through; ++k) through = crosses(pts[k], pts[k + 1], box);
          if (through && s.firstThrough.empty())
            s.firstThrough = "document " + std::to_string(d) + ": " + doc.edges[e].from + " to " + doc.edges[e].to +
                             " crosses " + id;
        }
        s.through += through ? 1 : 0;
      }
    }
    return s;
  }();
  return result;
}

}  // namespace

/// Every box of 200 generated graphs lands inside its container and apart from the boxes beside it (REQ-00210-2,
/// DS-867): driftcore's other layout tests check it on a few hand-written graphs.
TEST(TestLayoutSweep, EveryBoxOfTwoHundredGeneratedGraphsLandsInsideItsParentApartFromTheOthers) {
  EXPECT_EQ(sweep().documents, 200);
  EXPECT_EQ(sweep().overlap, 0);
  EXPECT_EQ(sweep().escaped, 0);
}

/// Every edge of 200 generated graphs between two placed boxes is given a route (REQ-00210-2, DS-867).
TEST(TestLayoutSweep, EveryEdgeOfTwoHundredGeneratedGraphsIsRouted) { EXPECT_EQ(sweep().unrouted, 0); }

/// How many edges are drawn through a box that is neither of their ends, counted and reported (DCD-19, DS-867). No
/// requirement promises that every edge goes round every box: that is DIA-04, still open. The count today is the ceiling, so
/// a change that draws more edges through boxes fails here and is seen; one that draws fewer passes, and lowers it.
// @verifies VER-00848-1
TEST(TestLayoutSweep, TheEdgesDrawnThroughABoxAreCountedAndDoNotRiseAboveTodays) {
  // of 2,941 edges in the 200 graphs, drawn through a box: 738 as of driftcore 0.2.4; 740 since jogs share rows
  // (DS-352): two cross-container edges whose shorter gap now runs past a box (739 with fewest rows), accepted; 617
  // since an edge between containers jogs in the gap where it passes the fewest boxes, unless that lays a leg along
  // another edge's (DS-1086); 142 since an edge whose one jog passes a box goes round it by a second, when that adds
  // at most two crossings (DS-1101)
  constexpr int kToday = 142;
  std::cout << "edges drawn through a box: " << sweep().through << " of " << sweep().edges << " (ceiling " << kToday
            << "); first: " << sweep().firstThrough << "\n";
  RecordProperty("edges_through_a_box", sweep().through);
  RecordProperty("edges", sweep().edges);
  EXPECT_LE(sweep().through, kToday) << "more edges are drawn through a box than before: see the first above";
}
