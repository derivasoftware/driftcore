#include <gtest/gtest.h>

#include <regex>
#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

/// A box's head band sits inside its outline, so its fill never covers the outline (DS-860): in a light palette the
/// band is the page's colour, and the outline's top and sides were lost under it.
TEST(TestHeadInsideOutline, TheHeadBandStartsHalfAPixelInsideTheOutline) {
  const drift::core::theme::Theme theme{drift::core::theme::Palette::plain()};
  drift::core::render::Notation notation;
  notation.members("members");
  const std::string doc = R"J({"ir": 1, "title": "t", "kind": "class", "nodes": [
    {"id": "a", "kind": "class", "label": "A", "sectionKinds": ["members"], "sections": [["+ n: int"]]},
    {"id": "b", "kind": "class", "label": "B"}], "edges": []})J";
  const std::string svg = drift::core::render::Svg(theme, notation).render(drift::core::render::IrDocument::parse(doc));
  const std::regex box(R"re(<rect x="(-?\d+)" y="(-?\d+)" width="(\d+)" height="(\d+)" rx="4"/><path class="pr-head" )re"
                       R"re(d="M(-?[\d.]+),(-?[\d.]+) H(-?[\d.]+) A[\d.]+,[\d.]+ 0 0 1 (-?[\d.]+),(-?[\d.]+) V(-?[\d.]+) H(-?[\d.]+) )re");
  int boxes = 0;
  for (auto m = std::sregex_iterator(svg.begin(), svg.end(), box); m != std::sregex_iterator(); ++m, ++boxes) {
    const double x = std::stod((*m)[1]), y = std::stod((*m)[2]), w = std::stod((*m)[3]);
    EXPECT_DOUBLE_EQ(std::stod((*m)[6]), y + 0.5) << "top";
    EXPECT_DOUBLE_EQ(std::stod((*m)[8]), x + w - 0.5) << "right";
    EXPECT_DOUBLE_EQ(std::stod((*m)[11]), x + 0.5) << "left";
  }
  EXPECT_EQ(boxes, 2);  // one with a compartment, one without
}

}  // namespace
