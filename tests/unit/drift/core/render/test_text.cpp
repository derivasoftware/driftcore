#include <gtest/gtest.h>

#include <string>

#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

const char* const kBaseAndChild = R"({"ir":1,"title":"Kin","kind":"class",
  "nodes":[{"id":"p@m::Base","kind":"box","label":"Base","classifier":"class"},
           {"id":"p@m::Child","kind":"box","label":"Child","classifier":"class"}],
  "edges":[{"from":"p@m::Child","to":"p@m::Base","kind":"inheritance"}]})";

/// A box diagram is drawn with box characters: each box its badge and name, the edge ending in its tip's glyph.
TEST(TestText, ADiagramIsDrawnWithEachBoxItsBadgeAndNameAndEachEdgeItsTip) {
  const std::string drawn = drift::core::render::Text(sketch::theme(), sketch::notation()).render(drift::core::render::IrDocument::parse(kBaseAndChild), false);
  EXPECT_NE(drawn.find("C Base"), std::string::npos) << drawn;
  EXPECT_NE(drawn.find("C Child"), std::string::npos) << drawn;
  EXPECT_NE(drawn.find("\xE2\x96\xB3"), std::string::npos) << drawn;  // △: inheritance goes up to the base
  EXPECT_EQ(drawn.find("\x1b["), std::string::npos);                  // no colour unless asked
}

/// The same document is drawn the same way at every draw.
TEST(TestText, ItIsDeterministic) {
  const drift::core::render::Text text(sketch::theme(), sketch::notation());
  const auto doc = drift::core::render::IrDocument::parse(kBaseAndChild);
  EXPECT_EQ(text.render(doc, false), text.render(doc, false));
  EXPECT_NE(text.render(doc, true).find("\x1b["), std::string::npos);  // coloured when asked
}

/// What a word is drawn as is the notation's (driftcore L4 to L7): with no notation, the edge ends in a plain arrow.
TEST(TestText, AnEdgeEndsInTheGlyphTheNotationGivesItsKind) {
  const drift::core::render::Notation plain;
  const std::string drawn = drift::core::render::Text(sketch::theme(), plain).render(drift::core::render::IrDocument::parse(kBaseAndChild), false);
  EXPECT_EQ(drawn.find("\xE2\x96\xB3"), std::string::npos) << drawn;
}

}  // namespace

#include "support_causal_notation.hpp"

namespace {

/// In text, a capsule its notation badges carries its letter; a node with no letter starts its name where the badge
/// would be; a latent node's frame is dashed; a bidirected edge has a tip at each end (DS-524).
TEST(TestText, ACapsuleCarriesItsBadgeALatentNodeIsDashedAndAnEdgeHasItsTipAtEachEnd) {
  const drift::core::render::Notation n = causalNotation();
  const std::string drawn = drift::core::render::Text(sketch::theme(), n).render(drift::core::render::IrDocument::parse(causalDocument()), false);
  EXPECT_NE(drawn.find("E smoking"), std::string::npos) << drawn;
  EXPECT_NE(drawn.find("O cancer"), std::string::npos) << drawn;
  EXPECT_NE(drawn.find("\xE2\x94\x86 genes"), std::string::npos) << drawn;  // ┆ genes: no badge slot before a role-less name
  EXPECT_NE(drawn.find("\xE2\x95\xAD\xE2\x94\x84"), std::string::npos) << drawn;  // ╭┄: the latent's dashed frame
  // the same document with no node kind dashed has no dashed frame
  const std::string plain = drift::core::render::Text(sketch::theme(), sketch::notation()).render(drift::core::render::IrDocument::parse(causalDocument()), false);
  EXPECT_EQ(plain.find("\xE2\x95\xAD\xE2\x94\x84"), std::string::npos) << plain;
  // a tip at each end: one more tip than the same edge with its tip at the target alone
  drift::core::render::Notation once = causalNotation();
  once.edge("bidirected", {drift::core::render::Notation::Tip::arrow, drift::core::render::Notation::Tip::arrow, true, false, false, false});
  const std::string single = drift::core::render::Text(sketch::theme(), once).render(drift::core::render::IrDocument::parse(causalDocument()), false);
  const auto tips = [](const std::string& t) {
    int count = 0;
    for (const char* tip : {"\xE2\x96\xB2", "\xE2\x96\xBC", "\xE2\x97\x80", "\xE2\x96\xB6"})  // ▲ ▼ ◀ ▶
      for (std::size_t at = t.find(tip); at != std::string::npos; at = t.find(tip, at + 1)) ++count;
    return count;
  };
  EXPECT_EQ(tips(drawn), tips(single) + 1) << drawn << single;
}

/// A box with no stereotype is 16 cells wide at least, unless its notation sets its own least width: then it fits
/// its label (DS-546).
TEST(TestText, ANodeWithNoStereotypeIsAsWideAsItsNotationSaysAtLeast) {
  const auto doc = drift::core::render::IrDocument::parse(causalDocument());
  const drift::core::render::Notation notation = causalNotation();  // held: Text keeps a reference to it (DS-864)
  const std::string padded = drift::core::render::Text(sketch::theme(), notation).render(doc, false);
  EXPECT_EQ(padded.find("E smoking \xE2\x94\x82"), std::string::npos) << padded;  // "E smoking │": no room left
  drift::core::render::Notation fitted = causalNotation();
  fitted.leastWidth(0);
  const std::string fit = drift::core::render::Text(sketch::theme(), fitted).render(doc, false);
  EXPECT_NE(fit.find("E smoking \xE2\x94\x82"), std::string::npos) << fit;
  EXPECT_NE(fit.find("O cancer \xE2\x94\x82"), std::string::npos) << fit;
}

}  // namespace
