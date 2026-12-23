// @verifies VER-00407-1
#include <gtest/gtest.h>

#include <algorithm>
#include <map>
#include <sstream>
#include <string>
#include <vector>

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
using drift::core::render::LayoutResult;
using drift::core::render::Rect;

/// A process language's notation (DS-664): a lane a column per role, activities as boxes, a gateway a diamond, a
/// start a ring and an end a bold one, the flows downwards. driftcore knows none of these words: they are the test's.
drift::core::render::Notation process() {
  drift::core::render::Notation n;
  n.shape("lane", Shape::band)
      .shape("task", Shape::box)
      .shape("gateway", Shape::diamond)
      .shape("start", Shape::ring)
      .shape("end", Shape::boldRing);
  n.edge("flow", {Tip::arrow, Tip::arrow, false, false, false, false, false});
  return n;
}

/// Two roles: the owner starts, asks, and decides; the agent drafts, revises and ends. Every flow but the first
/// crosses from one lane to the other, and one skips a layer.
const char* const kReview = R"J({"ir": 1, "title": "review", "kind": "process",
  "nodes": [{"id": "owner", "kind": "lane", "label": "Owner"},
            {"id": "agent", "kind": "lane", "label": "Agent"},
            {"id": "s", "kind": "start", "label": "begin", "parent": "owner", "title": "begin"},
            {"id": "ask", "kind": "task", "label": "ask for a change", "parent": "owner"},
            {"id": "draft", "kind": "task", "label": "draft it", "parent": "agent"},
            {"id": "ok", "kind": "gateway", "label": "X", "parent": "owner", "title": "approved?"},
            {"id": "revise", "kind": "task", "label": "revise", "parent": "agent"},
            {"id": "e", "kind": "end", "label": "done", "parent": "agent", "title": "done"}],
  "edges": [{"from": "s", "to": "ask", "kind": "flow"},
            {"from": "ask", "to": "draft", "kind": "flow"},
            {"from": "draft", "to": "ok", "kind": "flow"},
            {"from": "ok", "to": "revise", "kind": "flow"},
            {"from": "ok", "to": "e", "kind": "flow"},
            {"from": "ask", "to": "e", "kind": "flow"}]})J";

class TestLanes : public ::testing::Test {
 protected:
  const drift::core::theme::Theme theme_{drift::core::theme::Palette::plain()};
  const drift::core::render::Notation notation_ = process();
  const IrDocument doc_ = IrDocument::parse(kReview);

  LayoutResult placedSvg(const IrDocument& doc) const {
    return drift::core::render::Layout(drift::core::render::Metrics::svg(theme_.measures(drift::core::theme::Sink::svg)), notation_)
        .place(doc, 0, true);
  }
  LayoutResult placedText(const IrDocument& doc) const {
    return drift::core::render::Layout(drift::core::render::Metrics::text(theme_.measures(drift::core::theme::Sink::text)), notation_)
        .place(doc, 0, false);
  }
  static std::map<std::string, Rect> rects(const LayoutResult& lay) {
    std::map<std::string, Rect> out;
    for (const auto& p : lay.placed) out[p.node->id] = p.rect;
    return out;
  }
  /// Whether a segment from a to b passes through the inside of r, its border excluded.
  static bool crosses(const drift::core::render::Point& a, const drift::core::render::Point& b, const Rect& r) {
    const int x0 = std::min(a.x, b.x), x1 = std::max(a.x, b.x), y0 = std::min(a.y, b.y), y1 = std::max(a.y, b.y);
    return x0 < r.x + r.w && x1 > r.x && y0 < r.y + r.h && y1 > r.y && !(x0 == x1 && (x0 <= r.x || x0 >= r.x + r.w)) &&
           !(y0 == y1 && (y0 <= r.y || y0 >= r.y + r.h));
  }
  /// The routes of a placement that pass through a node they do not join, by edge.
  std::vector<std::string> throughNodes(const LayoutResult& lay, const IrDocument& doc) const {
    std::vector<std::string> bad;
    for (const auto& route : lay.routes) {
      const auto& e = doc.edges[route.first];
      const auto& pts = route.second.points;
      for (const auto& p : lay.placed) {
        if (p.node->id == e.from || p.node->id == e.to || notation_.shapeOf(p.node->kind) == Shape::band) continue;
        for (size_t i = 1; i < pts.size(); ++i) {
          if (crosses(pts[i - 1], pts[i], p.rect)) bad.push_back(e.from + "->" + e.to + " through " + p.node->id);
        }
      }
    }
    return bad;
  }
};

TEST_F(TestLanes, EachNodeIsPlacedInsideItsLanesColumn) {
  const auto r = rects(placedSvg(doc_));
  for (const auto& n : doc_.nodes) {
    if (n.parent.empty()) continue;
    const Rect& lane = r.at(n.parent);
    const Rect& box = r.at(n.id);
    EXPECT_GE(box.x, lane.x) << n.id;
    EXPECT_LE(box.x + box.w, lane.x + lane.w) << n.id;
    EXPECT_GE(box.y, lane.y) << n.id;
    EXPECT_LE(box.y + box.h, lane.y + lane.h) << n.id;
  }
}

TEST_F(TestLanes, LanesAreAdjacentColumnsOfOneHeight) {
  for (const auto& lay : {placedSvg(doc_), placedText(doc_)}) {
    const auto r = rects(lay);
    const Rect& owner = r.at("owner");
    const Rect& agent = r.at("agent");
    EXPECT_EQ(owner.x + owner.w, agent.x);  // the columns in the order written, no gap between them
    EXPECT_EQ(owner.y, agent.y);
    EXPECT_EQ(owner.h, agent.h);
  }
}

TEST_F(TestLanes, TheFlowRunsTopToBottomAcrossLanes) {
  const auto r = rects(placedSvg(doc_));
  for (const auto& e : doc_.edges) {
    EXPECT_LE(r.at(e.from).y + r.at(e.from).h, r.at(e.to).y) << e.from << "->" << e.to;
  }
}

TEST_F(TestLanes, ALaneIsAtLeastAsWideAsItsLabel) {
  const std::string name = "the role whose name is longer than anything it does";
  const auto doc = IrDocument::parse(R"J({"ir": 1, "title": "wide", "kind": "process",
    "nodes": [{"id": "l", "kind": "lane", "label": ")J" + name + R"J("},
              {"id": "a", "kind": "task", "label": "a", "parent": "l"}], "edges": []})J");
  const auto m = drift::core::render::Metrics::svg(theme_.measures(drift::core::theme::Sink::svg));
  const auto r = rects(placedSvg(doc));
  EXPECT_GE(r.at("l").w, static_cast<int>(name.size()) * m.CHAR_W);
  EXPECT_GE(r.at("a").x, r.at("l").x);
  EXPECT_LE(r.at("a").x + r.at("a").w, r.at("l").x + r.at("l").w);
}

// @verifies VER-00406-1
TEST_F(TestLanes, AnEdgeBetweenLanesPassesThroughNoNode) {
  const auto lay = placedSvg(doc_);
  EXPECT_EQ(lay.routes.size(), doc_.edges.size());
  const auto bad = throughNodes(lay, doc_);
  EXPECT_TRUE(bad.empty()) << (bad.empty() ? "" : bad.front());
}

// @verifies VER-00406-1
TEST_F(TestLanes, TextRoutesAnEdgeBetweenLanesAroundNodes) {
  const auto lay = placedText(doc_);
  EXPECT_EQ(lay.routes.size(), doc_.edges.size());
  const auto bad = throughNodes(lay, doc_);
  EXPECT_TRUE(bad.empty()) << (bad.empty() ? "" : bad.front());
}

// @verifies VER-00403-1
TEST_F(TestLanes, SvgDrawsEachLaneAsAColumnWithItsName) {
  const std::string svg = drift::core::render::Svg(theme_, notation_).render(doc_);
  const auto r = rects(placedSvg(doc_));
  for (const std::string id : {"owner", "agent"}) {
    const auto at = svg.find("data-id=\"" + id + "\"");
    ASSERT_NE(at, std::string::npos) << id;
    const std::string group = svg.substr(at, svg.find("</g>", at) - at);
    std::ostringstream rect;
    rect << "<rect x=\"" << r.at(id).x << "\" y=\"" << r.at(id).y << "\" width=\"" << r.at(id).w << "\" height=\"" << r.at(id).h << "\"";
    EXPECT_NE(group.find(rect.str()), std::string::npos) << group;
    EXPECT_EQ(group.find("rx="), std::string::npos) << group;  // square corners, so two lanes share a side
    EXPECT_NE(group.find(id == "owner" ? ">Owner</text>" : ">Agent</text>"), std::string::npos) << group;
  }
  // a lane is painted under the flows, as a container is
  EXPECT_LT(svg.find("data-id=\"agent\""), svg.find("<path", svg.find("</defs>")));
}

// @verifies VER-00403-1
TEST_F(TestLanes, TextDrawsEachLaneAsAFramedColumn) {
  const std::string text = drift::core::render::Text(theme_, notation_).render(doc_, false);
  std::istringstream in(text);
  std::string line;
  bool heads = false;
  while (std::getline(in, line)) {
    if (line.find(" Owner ") != std::string::npos && line.find(" Agent ") != std::string::npos) heads = true;
  }
  EXPECT_TRUE(heads) << text;  // both names on one row: the lanes side by side
  EXPECT_NE(text.find("ask for a change"), std::string::npos);
}

// @verifies VER-00403-1
TEST_F(TestLanes, ADrawingWithNoLaneIsUnchanged) {
  const auto doc = IrDocument::parse(R"J({"ir": 1, "title": "plain", "kind": "process",
    "nodes": [{"id": "a", "kind": "task", "label": "a"}, {"id": "b", "kind": "task", "label": "b"},
              {"id": "c", "kind": "task", "label": "c"}],
    "edges": [{"from": "a", "to": "b", "kind": "flow"}, {"from": "a", "to": "c", "kind": "flow"}]})J");
  drift::core::render::Notation without;
  without.shape("task", Shape::box);
  without.edge("flow", {Tip::arrow, Tip::arrow, false, false, false, false, false});
  EXPECT_EQ(drift::core::render::Svg(theme_, notation_).render(doc), drift::core::render::Svg(theme_, without).render(doc));
  EXPECT_EQ(drift::core::render::Text(theme_, notation_).render(doc, false), drift::core::render::Text(theme_, without).render(doc, false));
}

}  // namespace
