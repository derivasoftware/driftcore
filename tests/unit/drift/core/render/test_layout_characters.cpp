#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/text/Text.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

/// A box is as wide as its label's characters, not its bytes (REQ-00847-1): "Ñandú café ñ" and "Nandu cafe n" hold
/// as many characters each, so their boxes are drawn the same width.
TEST(TestLayoutCharacters, ALabelWithAccentsMakesABoxAsWideAsTheSameLabelWithout) {
  const drift::core::theme::Theme theme{sketch::palette()};
  const drift::core::render::Text text(theme, sketch::notation());
  const auto widthOf = [&text](const std::string& label) {
    const std::string drawn = text.render(drift::core::render::IrDocument::parse(
                                              R"({"nodes":[{"id":"a","kind":"box","label":")" + label + R"("}]})"),
                                          false);
    std::size_t widest = 0;  // the widest line of the drawing, in characters
    std::size_t from = 0;
    while (from < drawn.size()) {
      const std::size_t end = std::min(drawn.find('\n', from), drawn.size());
      widest = std::max(widest, drift::core::text::characters(drawn.substr(from, end - from)));
      from = end + 1;
    }
    return widest;
  };
  EXPECT_EQ(widthOf("Ñandú café ñ, Ñandú café ñ, Ñandú café ñ"), widthOf("Nandu cafe n, Nandu cafe n, Nandu cafe n"));
}

}  // namespace
