#include <gtest/gtest.h>

#include "sketch/Palette.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

/// What the terminal drawing draws with is read from the theme once (DS-393): each kind's badge colour is the
/// language's palette (DS-509), an abstract widget's its own, and a classifier the palette does not name the badge's.
TEST(TestTextPen, EachBadgeTakesTheColourItsLanguagesPaletteGivesItsKind) {
  const drift::core::theme::Theme theme{sketch::palette()};
  const drift::core::render::TextPen pen(theme);
  EXPECT_EQ(pen.badgeColour("gauge", false), theme.badges().at("gauge"));
  EXPECT_EQ(pen.badgeColour("widget", true), theme.abstractBadge());
  EXPECT_EQ(pen.badgeColour("", true), theme.abstractBadge());
  EXPECT_EQ(pen.badgeColour("gauge", true), theme.badges().at("gauge"));  // only a widget wears the abstract badge
  EXPECT_EQ(pen.badgeColour("lever", false), pen.badge);
  const drift::core::render::TextPen plain{drift::core::theme::Theme()};
  EXPECT_EQ(plain.badgeColour("gauge", false), plain.badge);  // a plain theme names no kind
}

/// Each change a diff marks has its mark and colour; a change the pen does not name is drawn as changed (DS-419).
TEST(TestTextPen, EachChangeHasItsMarkAndOneItDoesNotNameIsDrawnAsChanged) {
  const drift::core::render::TextPen pen{drift::core::theme::Theme{sketch::palette()}};
  EXPECT_EQ(pen.changeMarkOf("added").mark, "+");
  EXPECT_EQ(pen.changeMarkOf("removed").mark, "-");
  EXPECT_EQ(pen.changeMarkOf("renamed").mark, ">");
  EXPECT_EQ(pen.changeMarkOf("changed").mark, "~");
  EXPECT_EQ(pen.changeMarkOf("moved").mark, "~");
}

}  // namespace
