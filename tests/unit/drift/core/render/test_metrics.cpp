#include <gtest/gtest.h>

#include "drift/core/render/Layout.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

/// The metrics take their text measures from the theme and never write their own (DS-393): in pixels for SVG, in cells
/// for a terminal, where every other size is the cell's.
TEST(TestMetrics, EachTableTakesTheThemesTextMeasuresAndKeepsItsOwnSizes) {
  const drift::core::theme::Measures pixels{8, 18, 7}, cells{1, 1, 1};
  const drift::core::render::Metrics svg = drift::core::render::Metrics::svg(pixels);
  EXPECT_EQ(svg.CHAR_W, 8);
  EXPECT_EQ(svg.LINE_H, 18);
  EXPECT_EQ(svg.SMALL_W, 7);
  EXPECT_EQ(svg.BADGE_W, 20);
  EXPECT_EQ(svg.TABLE_MARKS, 0);  // SVG marks a cell by its style
  const drift::core::render::Metrics text = drift::core::render::Metrics::text(cells);
  EXPECT_EQ(text.CHAR_W, 1);
  EXPECT_EQ(text.BADGE_W, 2);
  EXPECT_EQ(text.PAD_Y, 1);
  EXPECT_EQ(text.TABLE_MARKS, 1);  // a terminal writes the mark
  EXPECT_LT(text.ASPECT, svg.ASPECT);  // a cell is about twice as tall as wide
}

}  // namespace
