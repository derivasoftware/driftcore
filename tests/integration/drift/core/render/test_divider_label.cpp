#include <gtest/gtest.h>

#include <regex>
#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

/// A frame of a sequence with two branches after the first, one of them a long condition (REQ-00811-1).
class TestDividerLabel : public ::testing::Test {
 protected:
  static drift::core::render::IrNode lane(const std::string& id) {
    drift::core::render::IrNode n;
    n.id = id;
    n.kind = "lifeline";
    n.label = id;
    n.classifier = "participant";
    return n;
  }
  static std::string drawn() {
    drift::core::render::IrDocument doc;
    doc.title = "S";
    drift::core::render::IrNode frame;
    frame.id = "f";
    frame.kind = "frame";
    frame.classifier = "alt";
    frame.label = "alt a";
    frame.span = {0, 2};
    frame.dividers = {{1, "else if " + std::string(120, 'x')}, {2, "else"}};
    doc.nodes = {lane("a"), lane("b"), frame};
    for (int row = 0; row < 3; ++row) {
      drift::core::render::IrEdge e = drift::core::render::IrEdge::between("a", "b", "message");
      e.label = "m";
      e.order = row;
      doc.edges.push_back(e);
    }
    return drift::core::render::Svg(drift::core::theme::Theme(sketch::palette()), sketch::notation()).render(doc);
  }
};

// @verifies VER-00811-1
TEST_F(TestDividerLabel, ALabelIsUnderItsLineAndInsideItsFrame) {
  const std::string svg = drawn();
  const std::regex line("<line class=\"pr-frame-divider\"[^>]* y1=\"([0-9]+)\" x2=\"([0-9]+)\"");
  const std::regex label("<text class=\"pr-frame-cond\" data-divider-row[^>]* x=\"([0-9]+)\" y=\"([0-9]+)\"");
  auto lines = std::sregex_iterator(svg.begin(), svg.end(), line);
  auto labels = std::sregex_iterator(svg.begin(), svg.end(), label);
  int seen = 0;
  for (; lines != std::sregex_iterator() && labels != std::sregex_iterator(); ++lines, ++labels, ++seen) {
    // the text stands on its baseline: 11 px of it are above, all under the line
    EXPECT_GE(std::stoi((*labels)[2]), std::stoi((*lines)[1]) + 11);
    EXPECT_GT(std::stoi((*lines)[2]) - std::stoi((*labels)[1]), 120 * 6);  // room for the longest, 6 px a character
  }
  EXPECT_EQ(seen, 2);
}

}  // namespace
