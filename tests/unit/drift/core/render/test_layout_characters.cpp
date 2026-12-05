#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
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

/// The notice under an SVG drawing sits in a box as wide as its characters (REQ-00847-1), accents or not.
TEST(TestLayoutCharacters, ANoticeWithAccentsGetsABoxAsWideAsTheSameNoticeWithout) {
  const drift::core::theme::Theme theme{sketch::palette()};
  const drift::core::render::Svg svg(theme, sketch::notation());
  const auto widthOf = [&svg](const std::string& notice) {
    const std::string drawn = svg.render(drift::core::render::IrDocument::parse(
        R"({"notice":")" + notice + R"(","nodes":[{"id":"a","kind":"box","label":"A"}]})"));
    const std::size_t box = drawn.find("<g class=\"pr-notice\">");
    const std::size_t width = drawn.find("width=\"", box);
    return box == std::string::npos ? std::string() : drawn.substr(width, drawn.find('"', width + 7) - width);
  };
  EXPECT_NE(widthOf("Nandu cafe n, Nandu cafe n"), "");
  EXPECT_EQ(widthOf("Ñandú café ñ, Ñandú café ñ"), widthOf("Nandu cafe n, Nandu cafe n"));
}

}  // namespace
