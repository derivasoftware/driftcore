#include <gtest/gtest.h>

#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

/// A message the last lifeline sends itself was cut at the drawing's edge: helper(a) read helper( (DIA-16, DS-849).
// @verifies VER-00761-1
TEST(TestSelfCallLabel, TheLastLanesMessageToItselfIsDrawnWhole) {
  const drift::core::theme::Theme theme{sketch::palette()};
  const auto document = drift::core::render::IrDocument::parse(
      R"J({"ir": 1, "title": "s", "nodes": [{"id": "a", "kind": "lifeline", "label": "caller"}, {"id": "b", "kind": "lifeline", "label": "hub"}],
          "edges": [{"from": "a", "to": "b", "kind": "message", "label": "top()", "order": 0},
                    {"from": "b", "to": "b", "kind": "message", "label": "helper(aVeryLongArgument)", "order": 1}]})J");
  const std::string text = drift::core::render::Text(theme, sketch::notation()).render(document, false);
  EXPECT_NE(text.find("helper(aVeryLongArgument)"), std::string::npos) << text;
  const std::string svg = drift::core::render::Svg(theme, sketch::notation()).render(document);
  const auto viewBox = svg.find("viewBox=\"");
  ASSERT_NE(viewBox, std::string::npos);
  int x = 0, y = 0, width = 0;
  ASSERT_EQ(std::sscanf(svg.c_str() + viewBox, "viewBox=\"%d %d %d", &x, &y, &width), 3);
  const auto label = svg.find(">helper(aVeryLongArgument)<");
  ASSERT_NE(label, std::string::npos);
  const auto at = svg.rfind(" x=\"", label);
  ASSERT_NE(at, std::string::npos);
  const int start = std::stoi(svg.substr(at + 4));
  EXPECT_LE(start + 25 * 7, x + width) << "the label ends past the drawing's right edge";
}

}  // namespace
