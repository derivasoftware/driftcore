#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

/// A language's own palette (the sketch fixture's), with one token's light colour set to `light`, or the token left
/// out when `light` is null.
drift::core::theme::Palette changed(const std::string& name, const char* light) {
  const drift::core::theme::Palette whole = sketch::palette();
  std::vector<drift::core::theme::Token> tokens;
  for (auto t : whole.tokens()) {
    if (t.name == name && light == nullptr) continue;
    if (t.name == name) t.light = light;
    tokens.push_back(t);
  }
  return drift::core::theme::Palette(tokens, whole.pages(), whole.drawingStyleSheet(), whole.badges(),
                                     whole.abstractBadge(), whole.abstractKinds(), whole.pageStyleSheets());
}

/// REQ-00844-1, as a language hands driftcore its palette: a palette that lacks a token the theme needs, or writes a
/// light colour in another form, is refused where the theme is made, and the token is named; the palette as the
/// language wrote it makes a theme that draws.
// @verifies VER-00844-1
TEST(TestPaletteRefused, ALanguagesPaletteWithATokenMissingOrMiswrittenIsRefusedAndTheWholeOneDraws) {
  const auto said = [](const drift::core::theme::Palette& palette) -> std::string {
    try {
      const drift::core::theme::Theme theme{palette};
      const std::string svg = drift::core::render::Svg(theme, sketch::notation())
                                  .render(drift::core::render::IrDocument::parse(
                                      R"({"ir": 1, "nodes": [{"id": "a", "kind": "box", "label": "A"}]})"));
      EXPECT_NE(svg.find("<svg"), std::string::npos);
    } catch (const std::invalid_argument& e) {
      return e.what();
    }
    return "";
  };
  EXPECT_EQ(said(changed("badge-abstract", nullptr)), "the palette has no token badge-abstract, which the theme needs");
  EXPECT_EQ(said(changed("muted", "#fff")), "the palette's token muted is \"#fff\": its light colour must be written #rrggbb");
  EXPECT_EQ(said(changed("vis-public", "var(--x)")), "the palette's token vis-public is \"var(--x)\": its light colour must be written #rrggbb");
  EXPECT_EQ(said(sketch::palette()), "");
}

}  // namespace
