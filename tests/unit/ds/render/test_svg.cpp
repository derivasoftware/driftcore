#include <gtest/gtest.h>

#include <string>

#include "driftspec/Notation.hpp"
#include "driftspec/Palette.hpp"
#include "ds/render/Ir.hpp"
#include "ds/render/Notation.hpp"
#include "ds/render/Svg.hpp"
#include "ds/theme/Theme.hpp"

namespace {

const ds::theme::Theme kTheme{driftspec::palette()};
const char* const kBaseAndChild = R"({"ir":1,"title":"Kin","kind":"class",
  "nodes":[{"id":"p@m::Base","kind":"box","label":"Base","classifier":"class"},
           {"id":"p@m::Child","kind":"box","label":"Child","classifier":"class"}],
  "edges":[{"from":"p@m::Child","to":"p@m::Base","kind":"inheritance"}]})";

/// A box diagram is one SVG: its stylesheet, every box by its identity and classifier, the edge ending in its tip.
TEST(TestSvg, ADiagramIsOneSvgWithItsStyleItsBoxesAndItsEdges) {
  const std::string svg = ds::render::Svg(kTheme, driftspec::notation()).render(ds::render::IrDocument::parse(kBaseAndChild));
  EXPECT_EQ(svg.rfind("<svg", 0), 0u) << svg.substr(0, 80);
  EXPECT_NE(svg.find("<style>"), std::string::npos);
  EXPECT_NE(svg.find("data-id=\"p@m::Base\" class=\"pr-box pr-classifier-class\""), std::string::npos);
  EXPECT_NE(svg.find("tri)\""), std::string::npos);  // inheritance ends in the hollow triangle
}

/// The same document is drawn the same way at every draw, its ids stable.
TEST(TestSvg, ItIsDeterministic) {
  const ds::render::Svg svg(kTheme, driftspec::notation());
  const auto doc = ds::render::IrDocument::parse(kBaseAndChild);
  EXPECT_EQ(svg.render(doc), svg.render(doc));
}

/// What a word is drawn as is the notation's (driftcore L4 to L7): with no notation, an edge kind has no tip in SVG.
TEST(TestSvg, AnEdgeIsDrawnAsTheNotationSaysItsKindIs) {
  const ds::render::Notation plain;
  const std::string svg = ds::render::Svg(kTheme, plain).render(ds::render::IrDocument::parse(kBaseAndChild));
  EXPECT_EQ(svg.find("marker-end="), std::string::npos);
}

}  // namespace
