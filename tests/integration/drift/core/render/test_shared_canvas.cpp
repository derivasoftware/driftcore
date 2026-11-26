#include <gtest/gtest.h>

#include <algorithm>
#include <regex>
#include <string>

#include "driftspec/Notation.hpp"
#include "driftspec/Palette.hpp"
#include "drift/core/render/ComposerFactory.hpp"
#include "drift/core/render/Figure.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

using drift::core::render::Figure;
using drift::core::render::IrDocument;
using drift::core::render::Rect;

const drift::core::theme::Theme kTheme{driftspec::palette()};

drift::core::render::IrNode box(const std::string& id) {
  drift::core::render::IrNode n;
  n.id = id;
  n.kind = "box";
  n.label = id;
  return n;
}

drift::core::render::IrEdge edge(const std::string& from, const std::string& to) {
  drift::core::render::IrEdge e;
  e.from = from;
  e.to = to;
  e.kind = "dependency";
  return e;
}

/// A document and its variant, as a pair is drawn (driftcause, DS-547): the variant adds a node and a relation that
/// lie outside the first document's rectangle.
IrDocument first() {
  IrDocument doc;
  doc.title = "g0";
  doc.nodes = {box("educ"), box("wage")};
  doc.edges = {edge("educ", "wage")};
  return doc;
}

IrDocument variant() {
  IrDocument doc = first();
  doc.title = "g1";
  doc.nodes.push_back(box("experience"));
  doc.nodes.push_back(box("occupation"));
  doc.edges.push_back(edge("experience", "occupation"));
  doc.edges.push_back(edge("occupation", "wage"));
  return doc;
}

/// The frame an SVG drawing is drawn in: its viewBox.
std::string frameOf(const std::string& svg) {
  std::smatch m;
  EXPECT_TRUE(std::regex_search(svg, m, std::regex(R"re(<svg [^>]*viewBox="([^"]+)")re")));
  return m[1];
}

Rect unionOf(const Rect& a, const Rect& b) {
  const int x = std::min(a.x, b.x), y = std::min(a.y, b.y);
  return {x, y, std::max(a.x + a.w, b.x + b.w) - x, std::max(a.y + a.h, b.y + b.h) - y};
}

/// Svg::draw frames a box drawing by the canvas its figure carries, so a pair drawn with the union of its layouts'
/// bounds shares one frame (DS-549); without a canvas each drawing is framed by what it draws, and the two differ.
class TestSharedCanvas : public ::testing::Test {
 protected:
  const drift::core::render::Metrics metrics = drift::core::render::Metrics::svg(kTheme.measures(drift::core::theme::Sink::svg));
  const drift::core::render::Svg svg{kTheme, driftspec::notation()};
  const IrDocument g0 = first();
  const IrDocument g1 = variant();

  Figure compose(const IrDocument& doc) const {
    return drift::core::render::ComposerFactory::of("boxes", "svg", metrics, driftspec::notation())->compose(doc, 0);
  }
};

TEST_F(TestSharedCanvas, APairDrawnWithOneCanvasSharesOneFrame) {
  Figure a = compose(g0);
  Figure b = compose(g1);
  // the variant's own nodes reach past the first's rectangle: the pair is framed alike only by the canvas
  const Rect& ra = a.layout.bounds;
  const Rect& rb = b.layout.bounds;
  EXPECT_TRUE(rb.x + rb.w > ra.x + ra.w || rb.y + rb.h > ra.y + ra.h || rb.x < ra.x || rb.y < ra.y);
  const Rect canvas = unionOf(ra, rb);
  a.canvas = canvas;
  b.canvas = canvas;
  EXPECT_EQ(frameOf(svg.draw(a)), frameOf(svg.draw(b)));
}

TEST_F(TestSharedCanvas, WithoutACanvasEachDrawingIsFramedByWhatItDraws) {
  const std::string a = svg.draw(compose(g0));
  const std::string b = svg.draw(compose(g1));
  EXPECT_NE(frameOf(a), frameOf(b));
  EXPECT_EQ(a, svg.render(g0));  // no canvas: the drawing is the one render has always made
}

TEST_F(TestSharedCanvas, TheCanvasIsTheFrameWithTheDrawingsMargin) {
  Figure a = compose(g0);
  a.canvas = Rect{-40, -30, 900, 500};
  const int pad = metrics.PAD_X;
  EXPECT_EQ(frameOf(svg.draw(a)), std::to_string(-40 - pad) + " " + std::to_string(-30 - pad) + " " + std::to_string(900 + 2 * pad) +
                                      " " + std::to_string(500 + 2 * pad));
}

}  // namespace
