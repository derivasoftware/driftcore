#include <gtest/gtest.h>

#include <regex>
#include <string>
#include <vector>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

// an outer frame with a short label round an inner one whose label is far wider than the lanes (DIA-19)
const char* const kNested = R"J({"ir": 1, "title": "nested", "kind": "sequence",
  "nodes": [{"id": "a", "kind": "lifeline", "classifier": "participant", "label": "a"},
            {"id": "b", "kind": "lifeline", "classifier": "participant", "label": "b"},
            {"id": "outer", "kind": "frame", "classifier": "loop", "label": "loop", "span": [0, 2]},
            {"id": "inner", "kind": "frame", "classifier": "alt", "label": "alt the inner frame's condition is much longer than the lanes are wide", "span": [1, 1]}],
  "edges": [{"from": "a", "to": "b", "kind": "message", "label": "m", "order": 0},
            {"from": "a", "to": "b", "kind": "message", "label": "n", "order": 1},
            {"from": "b", "to": "a", "kind": "message", "label": "o", "order": 2, "dashed": true}]})J";

struct Edges {
  double left = 0, right = 0;
};

/// Each frame's left and right edge, in the order the SVG draws them: the outer frame first.
std::vector<Edges> frames(const std::string& svg) {
  std::vector<Edges> out;
  const std::regex frame(R"re(<g class="pr-frame [^>]*>(?:<title>[^<]*</title>)?<rect x="(-?[\d.]+)" y="0" width="([\d.]+)")re");
  for (auto it = std::sregex_iterator(svg.begin(), svg.end(), frame); it != std::sregex_iterator(); ++it) {
    const double x = std::stod((*it)[1]);
    out.push_back({x, x + std::stod((*it)[2])});
  }
  return out;
}

/// A frame holds every frame inside it (REQ-00882-1, DS-887, DIA-19): an inner frame widened for its own long label widens the frame
/// round it too, so its right edge never sticks out past its outer frame's.
// @verifies VER-00883-1
TEST(TestFrameHoldsInner, AnInnerFrameWithALongLabelStaysInsideItsOuterFrame) {
  const drift::core::theme::Theme theme{sketch::palette()};
  const std::string svg = drift::core::render::Svg(theme, sketch::notation()).render(drift::core::render::IrDocument::parse(kNested));
  const std::vector<Edges> f = frames(svg);
  ASSERT_EQ(f.size(), 2u) << svg.substr(0, 400);
  EXPECT_LT(f[0].left, f[1].left);
  EXPECT_GT(f[0].right, f[1].right) << "outer ends at " << f[0].right << ", inner at " << f[1].right;
}

}  // namespace
