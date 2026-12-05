#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "sketch/Palette.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

/// The one source of style (DS-393): a token by its name, the font and how it measures on each sink, and the terminal's
/// palette with the colour a host that paints cells gives each code.
TEST(TestTheme, ATokenIsFoundByItsNameWithItsLightAndDarkValues) {
  const drift::core::theme::Theme theme{sketch::palette()};
  EXPECT_EQ(theme.token("text").light, "#2067fb");  // the language's (sketch's)
  EXPECT_EQ(theme.token("text").dark, "#00f118");
  EXPECT_EQ(theme.token("stroke-width").dark, "");  // the same in a dark page
  EXPECT_THROW(theme.token("no-such-token"), std::logic_error);
}

TEST(TestTheme, TheFontMeasuresInPixelsOnAPageAndInCellsInATerminal) {
  const drift::core::theme::Theme theme{sketch::palette()};
  EXPECT_EQ(theme.font().sizePx, 12);
  EXPECT_EQ(theme.measures(drift::core::theme::Sink::svg).advance, 8);
  EXPECT_EQ(theme.measures(drift::core::theme::Sink::svg).lineHeight, 18);
  EXPECT_EQ(theme.measures(drift::core::theme::Sink::text).advance, 1);
  EXPECT_EQ(theme.measures(drift::core::theme::Sink::text).lineHeight, 1);
}

/// The colour a host that paints cells gives each terminal code: the light value of the first role that names it, a
/// drawing token of the language's palette.
TEST(TestTheme, EveryTerminalCodeHasTheColourOfItsFirstRole) {
  const drift::core::theme::Theme theme{sketch::palette()};
  const auto& c = theme.cellColours();
  const auto rgb = [&theme](const char* token) {
    return static_cast<std::uint32_t>(std::stoul(theme.token(token).light.substr(1), nullptr, 16));
  };
  EXPECT_EQ(c.at("2"), rgb("muted"));
  EXPECT_EQ(c.at("34"), rgb("type"));
  EXPECT_EQ(c.at("32"), rgb("vis-public"));
  EXPECT_EQ(c.at("31"), rgb("vis-private"));
  EXPECT_EQ(c.at("33"), rgb("vis-protected"));
  EXPECT_EQ(c.at("35"), rgb("badge-abstract"));
  EXPECT_EQ(c.at("2"), 0xb1a56au);  // sketch's muted
  EXPECT_EQ(c.size(), 6u);
  EXPECT_EQ(theme.sgr(drift::core::theme::Role::protectedMember), "33");
}

/// A stylesheet with the theme's values put in (DS-477): {{name}} is a token's light value, {{name:dark}} its dark one
/// or the light one when it has none, {{font-family}} and {{font-size}} the font's; a token it lacks, or a placeholder
/// left open, is a logic error.
TEST(TestTheme, AStyleSheetIsFilledWithTheThemesValues) {
  const drift::core::theme::Theme theme;
  const std::vector<drift::core::theme::Token> tokens{{"ink", "#111111", "#eeeeee"}, {"edge", "#222222", ""}};
  EXPECT_EQ(theme.filled("a{{ink}} b{{ink:dark}} c{{edge:dark}} d", tokens), "a#111111 b#eeeeee c#222222 d");
  EXPECT_EQ(theme.filled("{{font-size}}px", tokens), std::to_string(theme.font().sizePx) + "px");
  EXPECT_EQ(theme.filled("{{font-family}}", tokens), theme.font().family);
  EXPECT_EQ(theme.filled("no placeholder", tokens), "no placeholder");
  EXPECT_THROW(theme.filled("{{paper}}", tokens), std::logic_error);
  EXPECT_THROW(theme.filled("{{ink", tokens), std::logic_error);
}

/// The terminal's palette (DS-393): one row per role the text drawing colours, each with its SGR parameter.
TEST(TestTheme, TheTerminalHasAColourForEveryRole) {
  const drift::core::theme::Theme theme;
  EXPECT_EQ(theme.terminal().size(), 11u);
  for (const auto& t : theme.terminal()) EXPECT_EQ(theme.sgr(t.role), t.sgr);
  EXPECT_EQ(theme.sgr(drift::core::theme::Role::publicMember), "32");
  EXPECT_EQ(theme.sgr(drift::core::theme::Role::edge), "");  // the terminal's own colour
}

/// What a palette must hold is checked where the theme is made (REQ-00844-1), and the error names the token.
TEST(TestThemePalette, APaletteWithoutATokenOrWithAColourInAnotherFormIsRefused) {
  using drift::core::theme::Palette;
  const auto said = [](const std::string& name, const char* value) -> std::string {
    const Palette plain = Palette::plain();
    std::vector<drift::core::theme::Token> tokens;
    for (auto t : plain.tokens()) {
      if (t.name == name && value == nullptr) continue;
      if (t.name == name) t.light = value;
      tokens.push_back(t);
    }
    try {
      drift::core::theme::Theme theme(Palette(tokens, {}, "", {}, "", {}));
    } catch (const std::invalid_argument& e) {
      return e.what();
    }
    return "";
  };
  EXPECT_EQ(said("muted", nullptr), "the palette has no token muted, which the theme needs");
  for (const char* value : {"red", "#fff", "var(--x)", "rgb(1,2,3)", "", "#12345g", "#1234567"})
    EXPECT_EQ(said("muted", value), "the palette's token muted is \"" + std::string(value) + "\": its light colour must be written #rrggbb");
  EXPECT_EQ(said("muted", "#12aBcF"), "");
}

}  // namespace
