#include <gtest/gtest.h>

#include <regex>
#include <string>
#include <vector>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

struct Box {
  int x, y, w, h;
};

bool overlaps(const Box& a, const Box& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }

/// A nested class diagram where one line runs through a box on its way (DIA-19 of the 0.3 analysis): its label "mid 1"
/// was printed over that box's «enum» mark.
const std::string kNested =
      R"J({"ir":1,"title":"CL_Nested","kind":"class","nodes":[{"classifier":"package","id":"zoo@outer","kind":"container)J"
      R"J(","label":"outer"},{"classifier":"package","id":"zoo@outer@middle","kind":"container","label":"middle","parent)J"
      R"J(":"zoo@outer"},{"classifier":"package","id":"zoo@outer@middle@inner","kind":"container","label":"inner","paren)J"
      R"J(t":"zoo@outer@middle"},{"classifier":"namespace","id":"zoo@outer@middle@inner@deep","kind":"container","label")J"
      R"J(:"deep","parent":"zoo@outer@middle@inner"},{"classifier":"namespace","id":"zoo@outer@middle@mid","kind":"conta)J"
      R"J(iner","label":"mid","parent":"zoo@outer@middle"},{"classifier":"namespace","id":"zoo@outer@top","kind":"contai)J"
      R"J(ner","label":"top","parent":"zoo@outer"},{"abstract":false,"classifier":"class","id":"zoo@outer@middle@inner@d)J"
      R"J(eep::Deep","kind":"box","label":"Deep","parent":"zoo@outer@middle@inner@deep","sectionKinds":["attributes","me)J"
      R"J(thods"],"sections":[["- lion: zoo@base::Lion"],["+ dig(node: zoo@pairs::Node) -> void"]]},{"abstract":false,"c)J"
      R"J(lassifier":"class","id":"zoo@outer@middle@mid::Mid","kind":"box","label":"Mid","parent":"zoo@outer@middle@mid")J"
      R"J(,"sectionKinds":["attributes"],"sections":[["- deep: zoo@outer@middle@inner@deep::Deep"]]},{"classifier":"enum)J"
      R"J(","id":"zoo@outer@top::Colour","kind":"box","label":"Colour","parent":"zoo@outer@top","sectionKinds":["attribu)J"
      R"J(tes"],"sections":[["Red","Green","Blue"]],"stereotype":"enum"},{"abstract":false,"classifier":"dataclass","id")J"
      R"J(:"zoo@outer@top::Point","kind":"box","label":"Point","parent":"zoo@outer@top","sectionKinds":["attributes"],"s)J"
      R"J(ections":[["+ x: int","+ y: int","+ colour: Colour"]]},{"abstract":false,"classifier":"class","id":"zoo@outer@)J"
      R"J(top::Top","kind":"box","label":"Top","parent":"zoo@outer@top","sectionKinds":["attributes"],"sections":[["- mi)J"
      R"J(d: zoo@outer@middle@mid::Mid","- points: std::vector<Point>"]]},{"classifier":"function","id":"zoo@outer@top::)J"
      R"J(helper","kind":"box","label":"helper","parent":"zoo@outer@top","sectionKinds":["methods"],"sections":[["+ help)J"
      R"J(er(p: Point) -> Top"]],"stereotype":"function"}],"edges":[{"from":"zoo@outer@middle@mid::Mid","kind":"composit)J"
      R"J(ion","label":"deep 1","to":"zoo@outer@middle@inner@deep::Deep"},{"from":"zoo@outer@top::Point","kind":"associa)J"
      R"J(tion","label":"colour 1","to":"zoo@outer@top::Colour"},{"from":"zoo@outer@top::Top","kind":"aggregation","labe)J"
      R"J(l":"mid 1","to":"zoo@outer@middle@mid::Mid"},{"from":"zoo@outer@top::Top","kind":"composition","label":"points)J"
      R"J( *","to":"zoo@outer@top::Point"},{"from":"zoo@outer@top::helper","kind":"dependency","to":"zoo@outer@top::Poin)J"
      R"J(t"},{"from":"zoo@outer@top::helper","kind":"dependency","to":"zoo@outer@top::Top"}]})J";

/// No label of a straight-line edge covers a box (DS-868): each one is set beside its line where its text is clear.
TEST(TestLabelsClearOfBoxes, NoLabelOfALineCoversABox) {
  const drift::core::theme::Theme theme{drift::core::theme::Palette::plain()};
  drift::core::render::Notation notation;
  notation.shape("container", drift::core::render::Notation::Shape::container)
      .shape("box", drift::core::render::Notation::Shape::box);
  const std::string svg = drift::core::render::Svg(theme, notation).render(drift::core::render::IrDocument::parse(kNested));
  std::vector<Box> boxes;
  const std::regex box(R"re(<rect x="(-?\d+)" y="(-?\d+)" width="(\d+)" height="(\d+)" rx="4"/>)re");
  for (auto m = std::sregex_iterator(svg.begin(), svg.end(), box); m != std::sregex_iterator(); ++m)
    boxes.push_back({std::stoi((*m)[1]), std::stoi((*m)[2]), std::stoi((*m)[3]), std::stoi((*m)[4])});
  ASSERT_EQ(boxes.size(), 6u);  // the six classes; the packages are frames, not boxes
  const std::regex label(R"re(<text class="pr-edge-label" x="(-?\d+)" y="(-?\d+)">([^<]*)</text>)re");
  int labels = 0;
  for (auto m = std::sregex_iterator(svg.begin(), svg.end(), label); m != std::sregex_iterator(); ++m, ++labels) {
    const std::string text = (*m)[3];
    const Box covers{std::stoi((*m)[1]), std::stoi((*m)[2]) - 11, static_cast<int>(text.size()) * 6, 13};
    for (const Box& b : boxes) EXPECT_FALSE(overlaps(covers, b)) << '"' << text << "\" covers a box at " << b.x << "," << b.y;
  }
  EXPECT_EQ(labels, 4);
}

/// The terminal sets each label by the same search (DS-868): it draws the boxes over the edges, so a label written under
/// a box would be lost; every label of the drawing is written whole.
TEST(TestLabelsClearOfBoxes, TheTerminalWritesEveryLabelWhole) {
  const drift::core::theme::Theme theme{drift::core::theme::Palette::plain()};
  drift::core::render::Notation notation;
  notation.shape("container", drift::core::render::Notation::Shape::container)
      .shape("box", drift::core::render::Notation::Shape::box);
  const std::string drawn = drift::core::render::Text(theme, notation).render(drift::core::render::IrDocument::parse(kNested), false);
  for (const char* label : {"deep 1", "colour 1", "mid 1", "points *"}) EXPECT_NE(drawn.find(label), std::string::npos) << label << "\n" << drawn;
}

}  // namespace
