#include <gtest/gtest.h>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "drift/core/theme/Theme.hpp"
#include "drift/core/theme/Writers.hpp"
#include "sketch/Palette.hpp"

namespace {

std::string fixture(const std::string& name) {
  std::ifstream in(std::string(DRIFTCORE_SOURCE_DIR) + "/fixtures/sketch/tests/theme/" + name, std::ios::binary);
  std::ostringstream text;
  text << in.rdbuf();
  return text.str();
}

/// The stylesheets written from the theme (DS-393), pinned to what they wrote when sketch's palette was made (DS-646):
/// a value the theme puts in wrong, or a token out of its place, shows here.
TEST(TestSvgStyleSheet, ItIsTheStyleSheetTheSvgCarried) {
  const drift::core::theme::Theme theme{sketch::palette()};
  const std::string pinned = fixture("svg.css");
  ASSERT_FALSE(pinned.empty());
  EXPECT_EQ(drift::core::theme::SvgStyleSheet().write(theme), pinned);
}

TEST(TestSequenceStyleSheet, ItIsTheStyleSheetASequenceCarried) {
  const drift::core::theme::Theme theme{sketch::palette()};
  const std::string pinned = fixture("sequence.css");
  ASSERT_FALSE(pinned.empty());
  EXPECT_EQ(drift::core::theme::SequenceStyleSheet().write(theme), pinned);
}

/// A page's variables are the stylesheet the language hands for the page with the page's tokens put in, light and
/// dark (DS-592).
TEST(TestPageVariables, APageIsItsStyleSheetWithItsTokensPutIn) {
  const drift::core::theme::Theme theme{sketch::palette()};
  EXPECT_EQ(drift::core::theme::PageVariables("panel").write(theme),
            ":root { --ink: #202830; --paper: #fafaf0; --mark: #c03050; }\n"
            "@media (prefers-color-scheme: dark) { :root { --ink: #e0e8f0; --paper: #101418; --mark: #c03050; } }\n");
}

TEST(TestPageVariables, APageTheLanguageHandsNoStyleSheetForIsALogicError) {
  const drift::core::theme::Theme plain;
  EXPECT_TRUE(plain.pageStyleSheets().empty());
  EXPECT_THROW(drift::core::theme::PageVariables("panel").write(plain), std::logic_error);
  const drift::core::theme::Theme theme{sketch::palette()};
  EXPECT_THROW(drift::core::theme::PageVariables("viewer").write(theme), std::logic_error);
}

TEST(TestThemeWriterFactory, ItNamesTheDrawingsWritersAndEachPageTheThemeHas) {
  const drift::core::theme::Theme theme{sketch::palette()};
  EXPECT_EQ(drift::core::theme::ThemeWriterFactory::of().size(), 2u);
  EXPECT_EQ(drift::core::theme::ThemeWriterFactory::of(drift::core::theme::Theme{}).size(), 2u);
  const auto writers = drift::core::theme::ThemeWriterFactory::of(theme);
  EXPECT_EQ(writers.size(), 3u);
  ASSERT_TRUE(writers.count("panel"));
  EXPECT_EQ(writers.at("panel")->write(theme), drift::core::theme::PageVariables("panel").write(theme));
  EXPECT_EQ(writers.at("svg")->write(theme), drift::core::theme::SvgStyleSheet().write(theme));
  EXPECT_EQ(writers.at("sequence")->write(theme), drift::core::theme::SequenceStyleSheet().write(theme));
}

}  // namespace
