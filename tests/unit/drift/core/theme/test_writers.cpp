#include <gtest/gtest.h>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "driftspec/Palette.hpp"
#include "drift/core/theme/Theme.hpp"
#include "drift/core/theme/Writers.hpp"

namespace {

std::string fixture(const std::string& name) {
  std::ifstream in(std::string(DRIFTSPEC_SOURCE_DIR) + "/fixtures/driftspec/tests/theme/" + name, std::ios::binary);
  std::ostringstream text;
  text << in.rdbuf();
  return text.str();
}

/// The stylesheets written from the theme (DS-393), pinned to what driftspec's own ds_theme writes on its main
/// (f1222061, DS-592): the fixtures are those outputs, so the fixture's palette drifting from driftspec's look, a value
/// the theme holds wrong, or a token out of its place, shows here.
TEST(TestSvgStyleSheet, ItIsTheStyleSheetTheSvgCarried) {
  const drift::core::theme::Theme theme{driftspec::palette()};
  EXPECT_EQ(drift::core::theme::SvgStyleSheet().write(theme), fixture("svg.css"));
}

TEST(TestSequenceStyleSheet, ItIsTheStyleSheetASequenceCarried) {
  const drift::core::theme::Theme theme{driftspec::palette()};
  EXPECT_EQ(drift::core::theme::SequenceStyleSheet().write(theme), fixture("sequence.css"));
}

TEST(TestPageVariables, EachPageIsWhatDriftSpecWritesForIt) {
  const drift::core::theme::Theme theme{driftspec::palette()};
  for (const char* page : {"viewer", "viewer-night", "live", "playground", "design-page"})
    EXPECT_EQ(drift::core::theme::PageVariables(page).write(theme), fixture(std::string(page) + ".css")) << page;
}

TEST(TestPageVariables, APageTheLanguageHandsNoStyleSheetForIsALogicError) {
  const drift::core::theme::Theme plain;
  EXPECT_TRUE(plain.pageStyleSheets().empty());
  EXPECT_THROW(drift::core::theme::PageVariables("viewer").write(plain), std::logic_error);
}

TEST(TestThemeWriterFactory, ItNamesTheDrawingsWritersAndEachPageTheThemeHas) {
  const drift::core::theme::Theme theme{driftspec::palette()};
  EXPECT_EQ(drift::core::theme::ThemeWriterFactory::of().size(), 2u);
  EXPECT_EQ(drift::core::theme::ThemeWriterFactory::of(drift::core::theme::Theme{}).size(), 2u);
  const auto writers = drift::core::theme::ThemeWriterFactory::of(theme);
  EXPECT_EQ(writers.size(), 7u);
  for (const char* page : {"viewer", "viewer-night", "live", "playground", "design-page"}) {
    ASSERT_TRUE(writers.count(page)) << page;
    EXPECT_EQ(writers.at(page)->write(theme), drift::core::theme::PageVariables(page).write(theme)) << page;
  }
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

TEST(TestPageVariables, ItWritesTheViewersTokensLightAndDark) { writesItsPage(drift::core::theme::PageVariables("viewer"), "viewer"); }

TEST(TestPageVariables, ItWritesTheNightThemesTokens) { writesItsPage(drift::core::theme::PageVariables("viewer-night"), "viewer-night"); }

TEST(TestPageVariables, ItWritesTheLivePagesTokensLightAndDark) { writesItsPage(drift::core::theme::PageVariables("live"), "live"); }

TEST(TestPageVariables, ItWritesThePlaygroundsTokensDarkFirst) {
  writesItsPage(drift::core::theme::PageVariables("playground"), "playground");
  const drift::core::theme::Theme theme{driftspec::palette()};
  const std::string written = drift::core::theme::PageVariables("playground").write(theme);
  // dark first: the page's own :root holds the dark values, the light ones come where a page sets data-theme
  EXPECT_LT(written.find(theme.page("playground").front().dark), written.find("data-theme=\"light\""));
}

TEST(TestPageVariables, ItWritesTheDesignPagesTokensLightAndDark) { writesItsPage(drift::core::theme::PageVariables("design-page"), "design-page"); }

}  // namespace
