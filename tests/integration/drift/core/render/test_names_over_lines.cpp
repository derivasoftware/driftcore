// @verifies VER-00885-1
#include <gtest/gtest.h>

#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

// a container whose name an edge into it crosses, and an edge with a label of several words
const char* const kCrossed = R"J({"ir": 1, "title": "crossed", "kind": "class",
  "nodes": [{"id": "outside", "kind": "box", "label": "outside"},
            {"id": "warehouse", "kind": "container", "label": "warehouse"},
            {"id": "counter", "kind": "box", "label": "counter", "parent": "warehouse"}],
  "edges": [{"from": "outside", "to": "counter", "kind": "dependency", "label": "passes as handler"}]})J";

std::string drawn(const char* doc = kCrossed) {
  const drift::core::theme::Theme theme{drift::core::theme::Palette::plain()};
  drift::core::render::Notation notation;
  notation.shape("container", drift::core::render::Notation::Shape::container).shape("box", drift::core::render::Notation::Shape::box);
  return drift::core::render::Svg(theme, notation).render(drift::core::render::IrDocument::parse(doc));
}

/// A container's name is drawn over the lines, on a patch of the container's colour (DS-891, DIA-19): an edge into the
/// container passes under its name instead of through it.
TEST(TestNamesOverLines, AContainersNameIsDrawnAfterTheLinesOnAPatchOfItsColour) {
  const std::string svg = drawn();
  const auto line = svg.find("class=\"pr-edge pr-edge-dependency\"");
  const auto name = svg.find("class=\"pr-container pr-container-name\" data-for=\"warehouse\"");
  ASSERT_NE(line, std::string::npos);
  ASSERT_NE(name, std::string::npos) << svg;
  EXPECT_LT(line, name);  // drawn after the line, so over it
  EXPECT_NE(svg.find("style=\"fill: var(--pr-container-fill); stroke: none\"", name), std::string::npos);
  EXPECT_NE(svg.find(">warehouse</text></g>", name), std::string::npos);
}

/// An edge's label is drawn on a patch of what lies under it (DS-891, DIA-19), so no line crosses it, nor the gaps
/// between its words.
TEST(TestNamesOverLines, AnEdgesLabelIsDrawnOnAPatch) {
  const std::string svg = drawn();
  const auto group = svg.find("<g class=\"pr-edge-label-group\"><rect class=\"pr-label-back");
  ASSERT_NE(group, std::string::npos) << svg;
  EXPECT_LT(group, svg.find(">passes as handler</text>"));
  EXPECT_NE(svg.find("style=\"fill: var(--pr-", group), std::string::npos);
}

/// A long name's patch covers the whole name, letter-spacing included (DS-891, review of core !87): no line shows
/// through its last letters.
TEST(TestNamesOverLines, ALongNamesPatchCoversItsLetterSpacingToo) {
  const std::string name = "a_warehouse_with_a_very_long_name";  // 33 letters
  std::string doc = kCrossed;
  doc.replace(doc.find("\"label\": \"warehouse\""), std::string("\"label\": \"warehouse\"").size(), "\"label\": \"" + name + "\"");
  const std::string svg = drawn(doc.c_str());
  const auto group = svg.find("class=\"pr-container pr-container-name\"");
  ASSERT_NE(group, std::string::npos) << svg;
  const auto at = svg.find("width=\"", group) + 7;
  const int patch = std::stoi(svg.substr(at));
  const drift::core::theme::Theme theme{drift::core::theme::Palette::plain()};
  const double advance = theme.measures(drift::core::theme::Sink::svg).advance * 11.0 / 12.0 + 0.4;  // 11 px letters, .4 px apart
  EXPECT_GE(patch, static_cast<int>(name.size() * advance) + 8) << "patch " << patch;  // the name, and 4 px each side
}

}  // namespace
