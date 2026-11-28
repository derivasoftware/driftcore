#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <string>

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
  EXPECT_EQ(theme.sgr(drift::core::theme::Role::changed), "33");
}

}  // namespace
