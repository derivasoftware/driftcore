#include <gtest/gtest.h>

#include <string>

#include "sketch/Palette.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"
#include "drift/core/theme/Writers.hpp"

namespace {

/// The core names no language (driftcore L8): the plain palette has no rule, token or badge by kind.
TEST(TestPalette, ThePlainPaletteNamesNoLanguagesKind) {
  const drift::core::theme::Palette plain = drift::core::theme::Palette::plain();
  for (const char* kind : {"interface", "enum", "dataclass", "function", "requirement", "verification", "constraint"}) {
    EXPECT_EQ(plain.drawingStyleSheet().find(kind), std::string::npos) << kind;
    for (const auto& t : plain.tokens()) EXPECT_EQ(t.name.find(kind), std::string::npos) << t.name;
  }
  EXPECT_TRUE(plain.badges().empty());
  EXPECT_TRUE(plain.pages().empty());
  // a plain theme still draws: every value its stylesheets ask for is one it has
  const drift::core::theme::Theme theme;
  EXPECT_NO_THROW(drift::core::theme::ThemeWriterFactory::of().at("svg")->write(theme));
  EXPECT_NO_THROW(drift::core::theme::ThemeWriterFactory::of().at("sequence")->write(theme));
}

/// A theme is what its language's palette says: its drawing stylesheet, its tokens and each kind's badge colour.
TEST(TestPalette, AThemeCarriesWhatItsLanguagesPaletteSays) {
  const drift::core::theme::Palette& palette = sketch::palette();
  const drift::core::theme::Theme theme(palette);
  EXPECT_EQ(theme.drawingStyleSheet(), palette.drawingStyleSheet());
  EXPECT_EQ(theme.tokens().size(), palette.tokens().size());
  EXPECT_EQ(theme.badges().at("gauge"), "33");
  EXPECT_EQ(theme.badges().at(""), theme.badges().at("widget"));  // a box that names no classifier is a widget
  EXPECT_EQ(theme.abstractBadge(), "35");
  EXPECT_TRUE(theme.abstractKinds().count("widget"));
  EXPECT_NE(drift::core::theme::ThemeWriterFactory::of().at("svg")->write(theme).find(".pr-classifier-widget .pr-badge"), std::string::npos);
}

}  // namespace
