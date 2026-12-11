#include <gtest/gtest.h>

#include <string>

#include "drift/core/viewer/ViewerPalette.hpp"

namespace {

using drift::core::viewer::ViewerPalette;

/// The palette names exactly the viewer's three pages, each with tokens and a stylesheet that places them, and the
/// palette the regions are written from holds them beside the plain palette's drawing (DS-1095).
TEST(TestViewerPalette, ItHoldsTheViewersThreePagesEachWithItsTokensAndStylesheet) {
  const auto pages = ViewerPalette::pages();
  const auto sheets = ViewerPalette::styleSheets();
  ASSERT_EQ(pages.size(), 3u);
  ASSERT_EQ(sheets.size(), 3u);
  for (const char* page : {"viewer", "viewer-night", "live"}) {
    ASSERT_TRUE(pages.count(page)) << page;
    ASSERT_TRUE(sheets.count(page)) << page;
    EXPECT_FALSE(pages.at(page).empty()) << page;
    EXPECT_NE(sheets.at(page).find("{{" + pages.at(page).front().name), std::string::npos) << page;
  }
  const auto palette = ViewerPalette::palette();
  EXPECT_EQ(palette.pages().size(), 3u);
  EXPECT_EQ(palette.pageStyleSheets().size(), 3u);
  EXPECT_EQ(palette.tokens().size(), drift::core::theme::Palette::plain().tokens().size());
}

}  // namespace
