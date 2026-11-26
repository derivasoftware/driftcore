#include <gtest/gtest.h>

#include "driftspec/Palette.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

/// What the terminal drawing draws with is read from the theme once (DS-393): each kind's badge colour is the
/// language's palette (DS-509), an abstract class's its own, and a classifier the palette does not name the badge's.
TEST(TestTextPen, EachBadgeTakesTheColourItsLanguagesPaletteGivesItsKind) {
  const drift::core::theme::Theme theme{driftspec::palette()};
  const drift::core::render::TextPen pen(theme);
  EXPECT_EQ(pen.badgeColour("interface", false), theme.badges().at("interface"));
  EXPECT_EQ(pen.badgeColour("class", true), theme.abstractBadge());
  EXPECT_EQ(pen.badgeColour("", true), theme.abstractBadge());
  EXPECT_EQ(pen.badgeColour("interface", true), theme.badges().at("interface"));  // only a class wears the abstract badge
  EXPECT_EQ(pen.badgeColour("usecase", false), pen.badge);
  const drift::core::render::TextPen plain{drift::core::theme::Theme()};
  EXPECT_EQ(plain.badgeColour("interface", false), plain.badge);  // a plain theme names no kind
}

/// Each change a diff marks has its mark and colour; a change the pen does not name is drawn as changed (DS-419).
TEST(TestTextPen, EachChangeHasItsMarkAndOneItDoesNotNameIsDrawnAsChanged) {
  const drift::core::render::TextPen pen{drift::core::theme::Theme{driftspec::palette()}};
  EXPECT_EQ(pen.changeMarkOf("added").mark, "+");
  EXPECT_EQ(pen.changeMarkOf("removed").mark, "-");
  EXPECT_EQ(pen.changeMarkOf("renamed").mark, ">");
  EXPECT_EQ(pen.changeMarkOf("changed").mark, "~");
  EXPECT_EQ(pen.changeMarkOf("moved").mark, "~");
}

}  // namespace
