// @verifies VER-01501-1
#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

#include "drift/core/layout/EngineFactory.hpp"
#include "drift/core/layout/Frame.hpp"
#include "drift/core/layout/Graph.hpp"
#include "drift/core/layout/Placement.hpp"
#include "drift/core/layout/RouterFactory.hpp"
#include "drift/core/layout/Spacing.hpp"

namespace {

using drift::core::layout::EngineFactory;
using drift::core::layout::Frame;
using drift::core::layout::Graph;
using drift::core::layout::JogPacking;
using drift::core::layout::Placement;
using drift::core::layout::RouterFactory;
using drift::core::layout::Spacing;

/// Jogs that do not overlap share a row (DS-352, REQ-01500-1): the layered engine with the orthogonal router, in either
/// packing the spacing names, over a gap crowded with turning edges.
class TestSharedJogRows : public ::testing::Test {
 protected:
  struct Segment {
    double y, left, right;
  };

  /// Two rows: four boxes above, eight below, each upper box joined to two lower boxes far from it, so most edges turn
  /// in the gap, some heading left and some right.
  static Frame boxes() {
    Frame root;
    for (int i = 0; i < 12; ++i) {
      Frame f;
      f.id = "n" + std::to_string(i);
      f.w = 90;
      f.h = 30;
      root.kids.push_back(f);
    }
    return root;
  }

  static Graph edges(const Frame& root) {
    Graph g;
    g.root = &root;
    for (std::size_t u = 0; u < 4; ++u) {  // box k is numbered k + 1: the root is 0
      g.edges.push_back({u + 1, 4 + (u * 3 + 5) % 8 + 1, false});
      g.edges.push_back({u + 1, 4 + (u * 5 + 2) % 8 + 1, false});
    }
    return g;
  }

  static Placement place(JogPacking packing) {
    Spacing s;
    s.jogPacking = packing;
    static const Frame root = boxes();
    return EngineFactory::layered(s, RouterFactory::orthogonal(s))->place(edges(root));
  }

  /// The horizontal pieces of every route, ends included, that lie between two bends: the jogs.
  static std::vector<Segment> jogs(const Placement& p) {
    std::vector<Segment> out;
    for (const auto& r : p.routes) {
      const auto& pts = r.second.points;
      for (std::size_t i = 1; i + 2 < pts.size(); ++i)
        if (pts[i].second == pts[i + 1].second && pts[i].first != pts[i + 1].first)
          out.push_back({pts[i].second, std::min(pts[i].first, pts[i + 1].first), std::max(pts[i].first, pts[i + 1].first)});
    }
    return out;
  }

  static double height(const Placement& p) {
    double h = 0;
    for (const auto& b : p.boxes) h = std::max(h, b.y + b.h);
    return h;
  }
};

TEST_F(TestSharedJogRows, NoTwoJogsOnOneRowOverlapInEitherPacking) {
  for (const JogPacking packing : {JogPacking::PerDirection, JogPacking::FewestRows}) {
    const std::vector<Segment> js = jogs(place(packing));
    ASSERT_GE(js.size(), 4u);
    for (std::size_t i = 0; i < js.size(); ++i)
      for (std::size_t k = i + 1; k < js.size(); ++k)
        if (js[i].y == js[k].y) EXPECT_TRUE(js[i].right < js[k].left || js[k].right < js[i].left) << i << " and " << k;
  }
}

TEST_F(TestSharedJogRows, JogsShareRowsAndTheFewestRowsAreNeverTaller) {
  const std::vector<Segment> js = jogs(place(JogPacking::FewestRows));
  std::vector<double> rows;
  for (const Segment& s : js) rows.push_back(s.y);
  std::sort(rows.begin(), rows.end());
  rows.erase(std::unique(rows.begin(), rows.end()), rows.end());
  EXPECT_LT(rows.size(), js.size());  // a row holds more than one
  EXPECT_LE(height(place(JogPacking::FewestRows)), height(place(JogPacking::PerDirection)));
}

}  // namespace
