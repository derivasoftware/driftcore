// @verifies VER-00402-2
#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "drift/core/theme/Theme.hpp"
#include "drift/core/theme/Writers.hpp"
#include "sketch/Palette.hpp"

namespace {

/// A language's look is its data (DS-592, DS-646): handed a language's palette, the theme writes its drawing in that
/// language's tokens and rules, and a writer for each page the language hands, with that page's tokens. A theme with
/// no page writes none.
TEST(TestLanguagePages, EveryFormIsWrittenFromTheLanguagesPalette) {
  const drift::core::theme::Theme theme{sketch::palette()};
  const auto writers = drift::core::theme::ThemeWriterFactory::of(theme);
  ASSERT_EQ(writers.size(), 3u);
  const std::string svg = writers.at("svg")->write(theme);
  EXPECT_NE(svg.find(".pr-classifier-widget .pr-badge"), std::string::npos);  // the language's own rule
  EXPECT_NE(svg.find(theme.token("badge-widget").light), std::string::npos);  // in its own colours
  EXPECT_NE(svg.find(theme.token("text").dark), std::string::npos);
  EXPECT_EQ(svg.find("{{"), std::string::npos);
  const std::string panel = writers.at("panel")->write(theme);
  for (const auto& t : theme.page("panel")) {
    EXPECT_NE(panel.find("--" + t.name + ": " + t.light), std::string::npos) << t.name;
    EXPECT_NE(panel.find("--" + t.name + ": " + (t.dark.empty() ? t.light : t.dark)), std::string::npos) << t.name;
  }
  EXPECT_EQ(panel.find("{{"), std::string::npos);
}

TEST(TestLanguagePages, ALanguageWithNoPageOfItsOwnHasNoPageWriter) {
  const drift::core::theme::Theme plain;
  const auto writers = drift::core::theme::ThemeWriterFactory::of(plain);
  EXPECT_EQ(writers.size(), 2u);
  EXPECT_TRUE(writers.count("svg") && writers.count("sequence"));
  EXPECT_THROW(drift::core::theme::PageVariables("panel").write(plain), std::logic_error);
}

}  // namespace
