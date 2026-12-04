#include <gtest/gtest.h>

#include <algorithm>
#include <map>
#include <memory>
#include <string>

#include "drift/core/render/Figure.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

const char* const kLoops = R"J({"ir": 1, "title": "loops", "kind": "class",
  "nodes": [{"id": "a", "kind": "box", "label": "Node"}, {"id": "b", "kind": "box", "label": "Right"},
            {"id": "c", "kind": "box", "label": "Under"}],
  "edges": [{"from": "a", "to": "a", "kind": "link", "label": "children"},
            {"from": "a", "to": "a", "kind": "link", "label": "parent"},
            {"from": "a", "to": "c", "kind": "link"}, {"from": "b", "to": "c", "kind": "link"}]})J";
const char* const kAlone = R"J({"ir": 1, "title": "alone", "kind": "class",
  "nodes": [{"id": "a", "kind": "box", "label": "Node"}],
  "edges": [{"from": "a", "to": "a", "kind": "link", "label": "children of the node"}]})J";

/// An edge of a node with itself (DIA-05): its loop and its label have room of their own.
class TestSelfLinks : public ::testing::Test {
 protected:
  const drift::core::theme::Theme theme_{drift::core::theme::Palette::plain()};
  const drift::core::render::Notation notation_;
};

TEST_F(TestSelfLinks, TheLabelsAreWholeInText) {
  const drift::core::render::Text text(theme_, notation_);
  EXPECT_NE(text.render(drift::core::render::IrDocument::parse(kAlone), false).find("children of the node"), std::string::npos);
  const std::string two = text.render(drift::core::render::IrDocument::parse(kLoops), false);
  EXPECT_NE(two.find("children"), std::string::npos) << two;
  EXPECT_NE(two.find("parent"), std::string::npos) << two;
}

TEST_F(TestSelfLinks, TheNextBoxStartsPastTheLoopsAndALoopGoesRoundTheLabelBeforeIt) {
  const auto doc = drift::core::render::IrDocument::parse(kLoops);
  const auto metrics = drift::core::render::Metrics::svg(theme_.measures(drift::core::theme::Sink::svg));
  const auto lay = drift::core::render::Layout(metrics, notation_).place(doc, 0, true);
  std::map<std::string, drift::core::render::Rect> box;
  for (const auto& p : lay.placed) box[p.node->id] = p.rect;
  const auto far = [&](std::size_t edge) {
    int x = 0;
    for (const auto& pt : lay.routes.at(edge).points) x = std::max(x, pt.x);
    return x;
  };
  EXPECT_GT(far(1), far(0) + 8 * metrics.CHAR_W);               // past the label "children"
  EXPECT_GT(box["b"].x, far(1) + 6 * metrics.CHAR_W);           // past the label "parent"
  EXPECT_EQ(lay.routes.at(0).points.front().x, box["a"].x + box["a"].w);  // the box is as wide as its text asks
}

TEST_F(TestSelfLinks, TheCanvasOfAnSvgHoldsTheLabel) {
  const auto doc = drift::core::render::IrDocument::parse(kAlone);
  const auto metrics = drift::core::render::Metrics::svg(theme_.measures(drift::core::theme::Sink::svg));
  const auto lay = drift::core::render::Layout(metrics, notation_).place(doc, 0, true);
  int far = 0;
  for (const auto& pt : lay.routes.at(0).points) far = std::max(far, pt.x);
  const std::string svg = drift::core::render::Svg(theme_, notation_).render(doc, 0);
  const std::size_t at = svg.find(" width=\"");
  ASSERT_NE(at, std::string::npos);
  EXPECT_GT(std::stoi(svg.substr(at + 8)), far + 20 * metrics.CHAR_W);
}

TEST_F(TestSelfLinks, ALabelInAnSvgIsClearOfTheLoopRoundIt) {
  const auto doc = drift::core::render::IrDocument::parse(kLoops);
  const auto metrics = drift::core::render::Metrics::svg(theme_.measures(drift::core::theme::Sink::svg));
  const auto lay = drift::core::render::Layout(metrics, notation_).place(doc, 0, true);
  const std::string svg = drift::core::render::Svg(theme_, notation_).render(doc, 0);
  const std::size_t label = svg.find("<text class=\"pr-edge-label\"");
  ASSERT_NE(label, std::string::npos);
  const int baseline = std::stoi(svg.substr(svg.find(" y=\"", label) + 4));
  const int top = lay.routes.at(1).points.front().y, bottom = lay.routes.at(1).points.back().y;
  EXPECT_GE(baseline - 11, top);  // its letters, 11 high, start under the outer loop's upper line
  EXPECT_LT(baseline, bottom);
}

TEST_F(TestSelfLinks, ABoxWithALoopStaysCentredOverTheBoxUnderIt) {
  const auto doc = drift::core::render::IrDocument::parse(R"J({"ir": 1, "title": "centred", "kind": "class",
    "nodes": [{"id": "a", "kind": "box", "label": "Node"}, {"id": "c", "kind": "box", "label": "A wider box under it"}],
    "edges": [{"from": "a", "to": "a", "kind": "link", "label": "children of the node"}, {"from": "a", "to": "c", "kind": "link"}]})J");
  const auto metrics = drift::core::render::Metrics::svg(theme_.measures(drift::core::theme::Sink::svg));
  const auto lay = drift::core::render::Layout(metrics, notation_).place(doc, 0, true);
  std::map<std::string, int> centre;
  for (const auto& p : lay.placed) centre[p.node->id] = p.rect.x + p.rect.w / 2;
  EXPECT_NEAR(centre["a"], centre["c"], 1);
}

TEST_F(TestSelfLinks, EachLoopOfABoxStartsAndEndsAtAPointOfItsOwn) {
  const auto doc = drift::core::render::IrDocument::parse(kLoops);
  const auto metrics = drift::core::render::Metrics::svg(theme_.measures(drift::core::theme::Sink::svg));
  const auto lay = drift::core::render::Layout(metrics, notation_).place(doc, 0, true);
  const auto &inner = lay.routes.at(0).points, &outer = lay.routes.at(1).points;
  EXPECT_LT(outer.front().y, inner.front().y);  // a tip drawn at one's end is not the other's
  EXPECT_GT(outer.back().y, inner.back().y);
}

}  // namespace
