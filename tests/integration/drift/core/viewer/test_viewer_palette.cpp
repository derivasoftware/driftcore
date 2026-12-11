#include <gtest/gtest.h>

#include <fstream>
#include <sstream>
#include <string>

#include "drift/core/theme/Theme.hpp"
#include "drift/core/theme/Writers.hpp"
#include "drift/core/viewer/ViewerPalette.hpp"

namespace {

/// The viewer's pages carry their colours between two markers, `/* theme: <page>, ... */` and `/* end theme: <page> */`;
/// what lies between is what the core's theme writes for the page from the viewer's palette (REQ-01479-1, DS-1095).
class TestViewerPalette : public ::testing::Test {
 protected:
  const drift::core::theme::Theme theme{drift::core::viewer::ViewerPalette::palette()};

  static std::string read(const std::string& path) {
    std::ifstream in(std::string(DRIFTCORE_SOURCE_DIR) + "/" + path, std::ios::binary);
    std::stringstream text;
    text << in.rdbuf();
    return text.str();
  }

  /// What lies between a page's two markers in its file, or "" when it has none.
  static std::string region(const std::string& text, const std::string& page) {
    const std::size_t open = text.find("/* theme: " + page + ", ");
    const std::size_t end = text.find("/* end theme: " + page + " */");
    if (open == std::string::npos || end == std::string::npos) return "";
    const std::size_t start = text.find('\n', open) + 1;
    return start <= end ? text.substr(start, end - start) : "";
  }
};

/// Each of the viewer's three pages carries, between its markers, what the theme writes for it: change a colour in the
/// palette and the check fails until tools/theme.py --write rewrites the pages (REQ-01479-1).
TEST_F(TestViewerPalette, EachPageOfTheViewerCarriesWhatTheThemeWritesForIt) {
  const auto writers = drift::core::theme::ThemeWriterFactory::of(theme);
  const std::pair<const char*, const char*> files[] = {
      {"viewer", "viewer/scene.html"},
      {"viewer-night", "viewer/themes/night.css"},
      {"live", "python/drift_core/live/live_page.py"},
  };
  for (const auto& f : files) {
    ASSERT_TRUE(writers.count(f.first)) << f.first;
    const std::string written = writers.at(f.first)->write(theme);
    ASSERT_FALSE(written.empty()) << f.first;
    EXPECT_EQ(region(read(f.second), f.first), written) << f.second << ": run tools/theme.py --write";
  }
}

/// The palette names exactly the viewer's three pages, each with tokens and a stylesheet that places them (REQ-01479-1).
TEST_F(TestViewerPalette, ThePaletteHoldsTheThreePagesEachWithItsTokensAndStylesheet) {
  const auto pages = drift::core::viewer::ViewerPalette::pages();
  const auto sheets = drift::core::viewer::ViewerPalette::styleSheets();
  ASSERT_EQ(pages.size(), 3u);
  ASSERT_EQ(sheets.size(), 3u);
  for (const auto& p : pages) {
    EXPECT_FALSE(p.second.empty()) << p.first;
    ASSERT_TRUE(sheets.count(p.first)) << p.first;
    EXPECT_NE(sheets.at(p.first).find("{{" + p.second.front().name), std::string::npos) << p.first;
  }
}

}  // namespace
