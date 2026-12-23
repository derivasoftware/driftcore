#include <gtest/gtest.h>

#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

/// REQ-00847-1, the way a consumer draws: two drawings from JSON whose texts have the same number of letters, one with
/// accents, come out the same size, as text and as SVG.
class TestWidthByCharacters : public ::testing::Test {
 protected:
  const drift::core::theme::Theme theme{sketch::palette()};

  static std::string json(const std::string& label) {
    return R"J({"ir": 1, "title": "t", "notice": ")J" + label + R"J(", "nodes": [{"id": "a", "kind": "box", "label": ")J" +
           label + R"J("}, {"id": "b", "kind": "box", "label": "B"}], "edges": [{"from": "a", "to": "b", "kind": "dependency", "label": ")J" +
           label + R"J("}]})J";
  }
  /// The drawing as text, each accented letter put back as its plain one, so two equal layouts read the same.
  std::string text(const std::string& label) const {
    std::string drawn =
        drift::core::render::Text(theme, sketch::notation()).render(drift::core::render::IrDocument::parse(json(label)), false);
    for (const auto& [accented, plain] : {std::pair<std::string, std::string>{"\xC3\x91", "N"}, {"\xC3\xBA", "u"}, {"\xC3\xA9", "e"}, {"\xC3\xB1", "n"}})
      for (std::size_t at = drawn.find(accented); at != std::string::npos; at = drawn.find(accented, at))
        drawn.replace(at, accented.size(), plain);
    return drawn;
  }
  std::string svgSize(const std::string& label) const {
    const std::string drawn =
        drift::core::render::Svg(theme, sketch::notation()).render(drift::core::render::IrDocument::parse(json(label)));
    const std::size_t at = drawn.find("viewBox=\"");
    return at == std::string::npos ? std::string() : drawn.substr(at, drawn.find('"', at + 9) - at);
  }
};

// @verifies VER-00847-1
TEST_F(TestWidthByCharacters, ADrawingWithAccentedLabelsIsTheSameSizeAsOneWithPlainLetters) {
  const std::string plain = "Nandu cafe n", accented = "\xC3\x91" "and\xC3\xBA caf\xC3\xA9 \xC3\xB1";
  EXPECT_EQ(text(accented), text(plain));
  EXPECT_NE(svgSize(plain), "");
  EXPECT_EQ(svgSize(accented), svgSize(plain));
}

}  // namespace
