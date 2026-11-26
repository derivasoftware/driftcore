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

#include "support_causal_notation.hpp"

namespace {

/// In text, a capsule its notation badges carries its letter; a node with no letter starts its name where the badge
/// would be; a latent node's frame is dashed; a bidirected edge has a tip at each end (DS-524).
TEST(TestText, ACapsuleCarriesItsBadgeALatentNodeIsDashedAndAnEdgeHasItsTipAtEachEnd) {
  const ds::render::Notation n = causalNotation();
  const std::string drawn = ds::render::Text(kTheme, n).render(ds::render::IrDocument::parse(causalDocument()), false);
  EXPECT_NE(drawn.find("E smoking"), std::string::npos) << drawn;
  EXPECT_NE(drawn.find("O cancer"), std::string::npos) << drawn;
  EXPECT_NE(drawn.find("\xE2\x94\x86 genes"), std::string::npos) << drawn;  // ┆ genes: no badge slot before a role-less name
  EXPECT_NE(drawn.find("\xE2\x95\xAD\xE2\x94\x84"), std::string::npos) << drawn;  // ╭┄: the latent's dashed frame
  // the same document with no node kind dashed has no dashed frame
  const std::string plain = ds::render::Text(kTheme, driftspec::notation()).render(ds::render::IrDocument::parse(causalDocument()), false);
  EXPECT_EQ(plain.find("\xE2\x95\xAD\xE2\x94\x84"), std::string::npos) << plain;
  // a tip at each end: one more tip than the same edge with its tip at the target alone
  ds::render::Notation once = causalNotation();
  once.edge("bidirected", {ds::render::Notation::Tip::arrow, ds::render::Notation::Tip::arrow, true, false, false, false});
  const std::string single = ds::render::Text(kTheme, once).render(ds::render::IrDocument::parse(causalDocument()), false);
  const auto tips = [](const std::string& t) {
    int count = 0;
    for (const char* tip : {"\xE2\x96\xB2", "\xE2\x96\xBC", "\xE2\x97\x80", "\xE2\x96\xB6"})  // ▲ ▼ ◀ ▶
      for (std::size_t at = t.find(tip); at != std::string::npos; at = t.find(tip, at + 1)) ++count;
    return count;
  };
  EXPECT_EQ(tips(drawn), tips(single) + 1) << drawn << single;
}

}  // namespace
