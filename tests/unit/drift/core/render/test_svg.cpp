#include <gtest/gtest.h>

#include <string>

#include "driftspec/Notation.hpp"
#include "driftspec/Palette.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

const drift::core::theme::Theme kTheme{driftspec::palette()};
const char* const kBaseAndChild = R"({"ir":1,"title":"Kin","kind":"class",
  "nodes":[{"id":"p@m::Base","kind":"box","label":"Base","classifier":"class"},
           {"id":"p@m::Child","kind":"box","label":"Child","classifier":"class"}],
  "edges":[{"from":"p@m::Child","to":"p@m::Base","kind":"inheritance"}]})";

/// A box diagram is one SVG: its stylesheet, every box by its identity and classifier, the edge ending in its tip.
TEST(TestSvg, ADiagramIsOneSvgWithItsStyleItsBoxesAndItsEdges) {
  const std::string svg = drift::core::render::Svg(kTheme, driftspec::notation()).render(drift::core::render::IrDocument::parse(kBaseAndChild));
  EXPECT_EQ(svg.rfind("<svg", 0), 0u) << svg.substr(0, 80);
  EXPECT_NE(svg.find("<style>"), std::string::npos);
  EXPECT_NE(svg.find("data-id=\"p@m::Base\" class=\"pr-box pr-classifier-class\""), std::string::npos);
  EXPECT_NE(svg.find("tri)\""), std::string::npos);  // inheritance ends in the hollow triangle
}

/// The same document is drawn the same way at every draw, its ids stable.
TEST(TestSvg, ItIsDeterministic) {
  const drift::core::render::Svg svg(kTheme, driftspec::notation());
  const auto doc = drift::core::render::IrDocument::parse(kBaseAndChild);
  EXPECT_EQ(svg.render(doc), svg.render(doc));
}

/// What a word is drawn as is the notation's (driftcore L4 to L7): with no notation, an edge kind has no tip in SVG.
TEST(TestSvg, AnEdgeIsDrawnAsTheNotationSaysItsKindIs) {
  const drift::core::render::Notation plain;
  const std::string svg = drift::core::render::Svg(kTheme, plain).render(drift::core::render::IrDocument::parse(kBaseAndChild));
  EXPECT_EQ(svg.find("marker-end="), std::string::npos);
}

}  // namespace

#include "support_causal_notation.hpp"

namespace {

/// A capsule its notation badges carries its badge; a node with no letter none; a tip at each end turns round at the
/// source, with its markers defined only in such a drawing (DS-524).
TEST(TestSvg, ACapsuleCarriesItsBadgeANodeWithNoLetterNoneAndAnEdgeItsTipAtEachEnd) {
  const drift::core::render::Notation n = causalNotation();
  const std::string svg = drift::core::render::Svg(kTheme, n).render(drift::core::render::IrDocument::parse(causalDocument()));
  const std::size_t x = svg.find("data-id=\"X\""), u = svg.find("data-id=\"U\"");
  ASSERT_NE(x, std::string::npos);
  ASSERT_NE(u, std::string::npos);
  const std::string node = svg.substr(x, svg.find("</g>", x) - x), latent = svg.substr(u, svg.find("</g>", u) - u);
  EXPECT_NE(node.find(">E</text>"), std::string::npos) << node;  // the exposure's badge, on its capsule
  EXPECT_EQ(node.find("class=\"pr-head\""), std::string::npos) << node;  // a capsule has no head band
  EXPECT_EQ(latent.find("pr-badge"), std::string::npos) << latent;  // no role, no badge
  EXPECT_NE(latent.find("class=\"pr-latent"), std::string::npos) << latent;  // the stylesheet dashes it by its class
  EXPECT_NE(svg.find("marker-start=\"url(#"), std::string::npos);
  EXPECT_NE(svg.find("arrow-start\" viewBox"), std::string::npos);
  EXPECT_NE(svg.find("orient=\"auto-start-reverse\""), std::string::npos);
  // a drawing with no such edge is written as it was: no markers turned round
  const std::string kin = drift::core::render::Svg(kTheme, driftspec::notation()).render(drift::core::render::IrDocument::parse(kBaseAndChild));
  EXPECT_EQ(kin.find("auto-start-reverse"), std::string::npos);
  EXPECT_EQ(kin.find("marker-start"), std::string::npos);
}

}  // namespace
