#include <gtest/gtest.h>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "driftspec/Palette.hpp"
#include "drift/core/theme/Theme.hpp"
#include "drift/core/theme/Writers.hpp"

namespace {

std::string driftspecWrites(const std::string& form) {
  std::ifstream in(std::string(DRIFTSPEC_SOURCE_DIR) + "/fixtures/driftspec/tests/theme/" + form + ".css", std::ios::binary);
  std::ostringstream text;
  text << in.rdbuf();
  return text.str();
}

/// A language's look is its data (DS-592): handed DriftSpec's palette, every form the theme's writers write (the
/// drawing, the sequence, and each of DriftSpec's pages) is what driftspec's own ds_theme writes, byte for byte; the
/// pages are the ones the language hands, and a theme with none writes none.
TEST(TestLanguagePages, EveryFormWrittenFromDriftSpecsPaletteIsWhatDriftSpecWrites) {
  const drift::core::theme::Theme theme{driftspec::palette()};
  const auto writers = drift::core::theme::ThemeWriterFactory::of(theme);
  ASSERT_EQ(writers.size(), 7u);
  for (const char* form : {"svg", "sequence", "viewer", "viewer-night", "live", "playground", "design-page"}) {
    ASSERT_TRUE(writers.count(form)) << form;
    const std::string expected = driftspecWrites(form);
    ASSERT_FALSE(expected.empty()) << form;
    EXPECT_EQ(writers.at(form)->write(theme), expected) << form;
  }
}

TEST(TestLanguagePages, ALanguageWithNoPageOfItsOwnHasNoPageWriter) {
  const drift::core::theme::Theme plain;
  const auto writers = drift::core::theme::ThemeWriterFactory::of(plain);
  EXPECT_EQ(writers.size(), 2u);
  EXPECT_TRUE(writers.count("svg") && writers.count("sequence"));
  EXPECT_THROW(drift::core::theme::PageVariables("viewer").write(plain), std::logic_error);
}

}  // namespace
