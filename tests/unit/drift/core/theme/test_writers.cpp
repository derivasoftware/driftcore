#include <gtest/gtest.h>

#include <fstream>
#include <sstream>
#include <string>

#include "driftspec/Palette.hpp"
#include "drift/core/theme/Theme.hpp"
#include "drift/core/theme/Writers.hpp"

namespace {

std::string fixture(const std::string& name) {
  std::ifstream in(std::string(DRIFTSPEC_SOURCE_DIR) + "/tests/unit/drift/core/theme/fixtures/" + name, std::ios::binary);
  std::ostringstream text;
  text << in.rdbuf();
  return text.str();
}

/// The stylesheets written from the theme (DS-393), pinned to the literals the SVG carried before the theme: the fixtures
/// are those literals as they were, so a value the theme holds wrong, or a token out of its place, shows here.
TEST(TestSvgStyleSheet, ItIsTheStyleSheetTheSvgCarried) {
  const drift::core::theme::Theme theme{driftspec::palette()};
  EXPECT_EQ(drift::core::theme::SvgStyleSheet().write(theme), fixture("style.css"));
}

TEST(TestSequenceStyleSheet, ItIsTheStyleSheetASequenceCarried) {
  const drift::core::theme::Theme theme{driftspec::palette()};
  EXPECT_EQ(drift::core::theme::SequenceStyleSheet().write(theme), fixture("sequence.css"));
}

TEST(TestThemeWriterFactory, ItNamesEveryWriterByTheFormItWrites) {
  const drift::core::theme::Theme theme{driftspec::palette()};
  const auto writers = drift::core::theme::ThemeWriterFactory::of();
  EXPECT_EQ(writers.size(), 7u);
  for (const char* page : {"viewer", "viewer-night", "live", "playground", "design-page"}) EXPECT_TRUE(writers.count(page)) << page;
  EXPECT_EQ(writers.at("svg")->write(theme), drift::core::theme::SvgStyleSheet().write(theme));
  EXPECT_EQ(writers.at("sequence")->write(theme), drift::core::theme::SequenceStyleSheet().write(theme));
}

/// A page's writer puts each of its page's tokens where the page reads it (DS-393): every value of the page, light and
/// dark, is in what it writes, and nothing else of the theme is. The pages carry it between their theme markers
/// (tools/theme.py, the ctest theme_pages).
void writesItsPage(const drift::core::theme::IThemeWriter& writer, const char* page) {
  const drift::core::theme::Theme theme{driftspec::palette()};
  const std::string written = writer.write(theme);
  for (const auto& t : theme.page(page)) {
    EXPECT_NE(written.find("--" + t.name), std::string::npos) << page << " " << t.name;
    if (!t.light.empty()) {
      EXPECT_NE(written.find(t.light), std::string::npos) << page << " " << t.name;
    }
    if (!t.dark.empty()) {
      EXPECT_NE(written.find(t.dark), std::string::npos) << page << " " << t.name << " dark";
    }
  }
  EXPECT_EQ(written.find("{{"), std::string::npos) << page << ": a placeholder left";
}

TEST(TestViewerVariables, ItWritesTheViewersTokensLightAndDark) { writesItsPage(drift::core::theme::ViewerVariables(), "viewer"); }

TEST(TestViewerNightVariables, ItWritesTheNightThemesTokens) { writesItsPage(drift::core::theme::ViewerNightVariables(), "viewer-night"); }

TEST(TestLivePageVariables, ItWritesTheLivePagesTokensLightAndDark) { writesItsPage(drift::core::theme::LivePageVariables(), "live"); }

TEST(TestPlaygroundVariables, ItWritesThePlaygroundsTokensDarkFirst) {
  writesItsPage(drift::core::theme::PlaygroundVariables(), "playground");
  const drift::core::theme::Theme theme{driftspec::palette()};
  const std::string written = drift::core::theme::PlaygroundVariables().write(theme);
  // dark first: the page's own :root holds the dark values, the light ones come where a page sets data-theme
  EXPECT_LT(written.find(theme.page("playground").front().dark), written.find("data-theme=\"light\""));
}

TEST(TestDesignPageVariables, ItWritesTheDesignPagesTokensLightAndDark) { writesItsPage(drift::core::theme::DesignPageVariables(), "design-page"); }

}  // namespace
