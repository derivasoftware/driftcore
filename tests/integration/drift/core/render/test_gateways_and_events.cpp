// @verifies VER-00404-1
#include <gtest/gtest.h>

#include <map>
#include <regex>
#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

using Shape = drift::core::render::Notation::Shape;
using Tip = drift::core::render::Notation::Tip;
using drift::core::render::IrDocument;

/// A gateway a diamond, a start a ring, an end a bold ring (DS-664): the shapes are driftcore's, the words the test's.
class TestGatewaysAndEvents : public ::testing::Test {
 protected:
  static drift::core::render::Notation process() {
    drift::core::render::Notation n;
    n.shape("task", Shape::box).shape("gateway", Shape::diamond).shape("start", Shape::ring).shape("end", Shape::boldRing);
    n.edge("flow", {Tip::arrow, Tip::arrow, false, false, false, false, false});
    return n;
  }
  static IrDocument flow() {
    return IrDocument::parse(R"J({"ir": 1, "title": "flow", "kind": "process",
      "nodes": [{"id": "s", "kind": "start", "label": "begin", "title": "begin"},
                {"id": "g", "kind": "gateway", "label": "X", "title": "which way?"},
                {"id": "a", "kind": "task", "label": "act"},
                {"id": "e", "kind": "end", "label": "finish", "title": "finish"}],
      "edges": [{"from": "s", "to": "g", "kind": "flow"}, {"from": "g", "to": "a", "kind": "flow"},
                {"from": "a", "to": "e", "kind": "flow"}]})J");
  }
  /// The markup of the node `id` in an SVG: its group.
  static std::string groupOf(const std::string& svg, const std::string& id) {
    const auto at = svg.find("data-id=\"" + id + "\"");
    if (at == std::string::npos) return "";
    return svg.substr(at, svg.find("</g>", at) - at);
  }
  static double strokeOf(const std::string& group) {
    std::smatch m;
    if (!std::regex_search(group, m, std::regex("stroke-width: ([0-9.]+)"))) return 0;
    return std::stod(m[1].str());
  }
  const drift::core::theme::Theme theme_{drift::core::theme::Palette::plain()};
  const drift::core::render::Notation notation_ = process();
};

TEST_F(TestGatewaysAndEvents, ADiamondIsDrawnAsADiamondWithItsLabel) {
  const IrDocument doc = flow();
  const auto lay = drift::core::render::Layout(drift::core::render::Metrics::svg(theme_.measures(drift::core::theme::Sink::svg)), notation_)
                       .place(doc, 0, true);
  drift::core::render::Rect r;
  for (const auto& p : lay.placed)
    if (p.node->id == "g") r = p.rect;
  EXPECT_EQ(r.w, r.h);  // a square turned on its corner
  const std::string g = groupOf(drift::core::render::Svg(theme_, notation_).render(doc), "g");
  const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
  const std::string points = std::to_string(cx) + "," + std::to_string(r.y) + " " + std::to_string(r.x + r.w) + "," + std::to_string(cy) +
                             " " + std::to_string(cx) + "," + std::to_string(r.y + r.h) + " " + std::to_string(r.x) + "," + std::to_string(cy);
  EXPECT_NE(g.find("<polygon points=\"" + points + "\""), std::string::npos) << g;
  EXPECT_NE(g.find("x=\"" + std::to_string(cx) + "\""), std::string::npos) << g;
  EXPECT_NE(g.find("text-anchor=\"middle\">X</text>"), std::string::npos) << g;
  EXPECT_NE(g.find("<title>which way?</title>"), std::string::npos) << g;
}

TEST_F(TestGatewaysAndEvents, TextDrawsADiamondBetweenAngleBrackets) {
  const std::string text = drift::core::render::Text(theme_, notation_).render(flow(), false);
  EXPECT_NE(text.find("<X>"), std::string::npos) << text;
}

// @verifies VER-00405-1
TEST_F(TestGatewaysAndEvents, ARingIsAThinCircleAndABoldRingAThickOne) {
  const std::string svg = drift::core::render::Svg(theme_, notation_).render(flow());
  const std::string s = groupOf(svg, "s"), e = groupOf(svg, "e");
  for (const std::string& g : {s, e}) {
    EXPECT_NE(g.find("<circle"), std::string::npos) << g;
    EXPECT_NE(g.find("fill: none"), std::string::npos) << g;
    EXPECT_EQ(g.find("<text"), std::string::npos) << g;  // no label written: its title is its tooltip
  }
  EXPECT_GT(strokeOf(s), 0);
  EXPECT_GT(strokeOf(e), strokeOf(s));
  EXPECT_NE(s.find("<title>begin</title>"), std::string::npos) << s;
}

// @verifies VER-00405-1
TEST_F(TestGatewaysAndEvents, TextDrawsARingAndABoldRing) {
  const std::string text = drift::core::render::Text(theme_, notation_).render(flow(), false);
  EXPECT_NE(text.find("\xE2\x97\x8B"), std::string::npos) << text;  // ○
  EXPECT_NE(text.find("\xE2\x97\x8E"), std::string::npos) << text;  // ◎
  EXPECT_EQ(text.find("begin"), std::string::npos) << text;
  EXPECT_EQ(text.find("finish"), std::string::npos) << text;
}

}  // namespace
