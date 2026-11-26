#include <gtest/gtest.h>

#include <string>

#include "driftspec/Notation.hpp"
#include "driftspec/Palette.hpp"
#include "ds/render/Ir.hpp"
#include "ds/render/Notation.hpp"
#include "ds/render/Text.hpp"
#include "ds/theme/Theme.hpp"

namespace {

const ds::theme::Theme kTheme{driftspec::palette()};
const char* const kBaseAndChild = R"({"ir":1,"title":"Kin","kind":"class",
  "nodes":[{"id":"p@m::Base","kind":"box","label":"Base","classifier":"class"},
           {"id":"p@m::Child","kind":"box","label":"Child","classifier":"class"}],
  "edges":[{"from":"p@m::Child","to":"p@m::Base","kind":"inheritance"}]})";

/// A box diagram is drawn with box characters: each box its badge and name, the edge ending in its tip's glyph.
TEST(TestText, ADiagramIsDrawnWithEachBoxItsBadgeAndNameAndEachEdgeItsTip) {
  const std::string drawn = ds::render::Text(kTheme, driftspec::notation()).render(ds::render::IrDocument::parse(kBaseAndChild), false);
  EXPECT_NE(drawn.find("C Base"), std::string::npos) << drawn;
  EXPECT_NE(drawn.find("C Child"), std::string::npos) << drawn;
  EXPECT_NE(drawn.find("\xE2\x96\xB3"), std::string::npos) << drawn;  // △: inheritance goes up to the base
  EXPECT_EQ(drawn.find("\x1b["), std::string::npos);                  // no colour unless asked
}

/// The same document is drawn the same way at every draw.
TEST(TestText, ItIsDeterministic) {
  const ds::render::Text text(kTheme, driftspec::notation());
  const auto doc = ds::render::IrDocument::parse(kBaseAndChild);
  EXPECT_EQ(text.render(doc, false), text.render(doc, false));
  EXPECT_NE(text.render(doc, true).find("\x1b["), std::string::npos);  // coloured when asked
}

/// What a word is drawn as is the notation's (driftcore L4 to L7): with no notation, the edge ends in a plain arrow.
TEST(TestText, AnEdgeEndsInTheGlyphTheNotationGivesItsKind) {
  const ds::render::Notation plain;
  const std::string drawn = ds::render::Text(kTheme, plain).render(ds::render::IrDocument::parse(kBaseAndChild), false);
  EXPECT_EQ(drawn.find("\xE2\x96\xB3"), std::string::npos) << drawn;
}

}  // namespace
