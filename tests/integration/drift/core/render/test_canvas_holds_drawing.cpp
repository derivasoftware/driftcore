// @verifies VER-00353-1
#include <gtest/gtest.h>

#include <regex>
#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

// a module map whose one arrow carries two function names, its label left unplaced by the router
const char* const kMap = R"J({"ir": 1, "title": "map", "kind": "class",
  "nodes": [{"id": "config", "kind": "box", "classifier": "namespace", "label": "config", "sectionKinds": ["function"], "sections": [["config_load"]]},
            {"id": "ini", "kind": "box", "classifier": "namespace", "label": "ini", "sectionKinds": ["function"], "sections": [["ini_parse", "ini_parse_string"]]}],
  "edges": [{"from": "config", "to": "ini", "kind": "dependency", "label": "ini_parse\nini_parse_string"}]})J";
// a callers drawing of narrow boxes and one long label
const char* const kCallers = R"J({"ir": 1, "title": "callers", "kind": "callers",
  "nodes": [{"id": "twice", "kind": "box", "classifier": "function", "label": "twice"},
            {"id": "apply", "kind": "box", "classifier": "function", "label": "apply"},
            {"id": "start", "kind": "box", "classifier": "function", "label": "start"}],
  "edges": [{"from": "apply", "to": "twice", "kind": "call", "label": "via f · ⟳ · handed in by start"},
            {"from": "start", "to": "apply", "kind": "call"}]})J";
// three frames nested round the caller's lane
const char* const kFrames = R"J({"ir": 1, "title": "frames", "kind": "sequence",
  "nodes": [{"id": "caller", "kind": "lifeline", "classifier": "actor", "label": "caller"},
            {"id": "hub", "kind": "lifeline", "classifier": "participant", "label": "self: Hub"},
            {"id": "p", "kind": "lifeline", "classifier": "participant", "label": "p: P"},
            {"id": "f0", "kind": "frame", "classifier": "alt", "label": "alt kind is one", "span": [1, 6], "dividers": [{"at": 2, "label": "else"}]},
            {"id": "f1", "kind": "frame", "classifier": "alt", "label": "alt kind is two", "span": [2, 6], "dividers": [{"at": 3, "label": "else"}]},
            {"id": "f2", "kind": "frame", "classifier": "alt", "label": "alt kind is three", "span": [3, 6], "dividers": [{"at": 6, "label": "else"}]}],
  "edges": [{"from": "caller", "to": "hub", "kind": "message", "label": "chain(kind: int)", "order": 0},
            {"from": "hub", "to": "caller", "kind": "message", "label": "return 1", "order": 1, "dashed": true},
            {"from": "hub", "to": "caller", "kind": "message", "label": "return 2", "order": 2, "dashed": true},
            {"from": "hub", "to": "p", "kind": "message", "label": "op(3)", "order": 3},
            {"from": "p", "to": "hub", "kind": "message", "label": "a", "order": 4, "dashed": true},
            {"from": "hub", "to": "caller", "kind": "message", "label": "return 3", "order": 5, "dashed": true},
            {"from": "hub", "to": "caller", "kind": "message", "label": "return 4", "order": 6, "dashed": true}]})J";

// one frame on two narrow lanes, its second branch's condition far longer than the lanes are wide
const char* const kDivider = R"J({"ir": 1, "title": "divider", "kind": "sequence",
  "nodes": [{"id": "a", "kind": "lifeline", "classifier": "participant", "label": "a"},
            {"id": "b", "kind": "lifeline", "classifier": "participant", "label": "b"},
            {"id": "f", "kind": "frame", "classifier": "alt", "label": "alt x", "span": [0, 1],
             "dividers": [{"at": 1, "label": "the second branch is taken when nothing else holds"}]}],
  "edges": [{"from": "a", "to": "b", "kind": "message", "label": "m", "order": 0},
            {"from": "b", "to": "a", "kind": "message", "label": "n", "order": 1, "dashed": true}]})J";

struct Box {
  double x = 0, w = 0;
};

Box viewBox(const std::string& svg) {
  std::smatch m;
  EXPECT_TRUE(std::regex_search(svg, m, std::regex(R"re(viewBox="(-?[\d.]+) -?[\d.]+ ([\d.]+) )re"))) << svg.substr(0, 300);
  return {std::stod(m[1]), std::stod(m[2])};
}

/// What a drawing writes lies inside its canvas (DS-863, DIA-10): no label, tag or frame is cut by the picture's edge.
class TestCanvasHoldsDrawing : public ::testing::Test {
 protected:
  std::string svg(const char* ir) const { return drift::core::render::Svg(theme_, notation_).render(drift::core::render::IrDocument::parse(ir), 0); }
  std::string text(const char* ir) const { return drift::core::render::Text(theme_, notation_).render(drift::core::render::IrDocument::parse(ir), false, 0); }
  int charW() const { return theme_.measures(drift::core::theme::Sink::svg).advance; }
  const drift::core::theme::Theme theme_{sketch::palette()};  // the tests' own language draws sequences (DS-646)
  const drift::core::render::Notation notation_ = sketch::notation();
};

TEST_F(TestCanvasHoldsDrawing, AnArrowsLabelBesideItsMiddleIsInsideThePicture) {
  const std::string drawn = svg(kMap);
  std::smatch m;
  ASSERT_TRUE(std::regex_search(drawn, m, std::regex(R"re(<text class="pr-edge-label" x="(-?\d+))re"))) << drawn;
  const Box canvas = viewBox(drawn);
  EXPECT_LE(std::stod(m[1]) + 16 * charW(), canvas.x + canvas.w);  // "ini_parse_string", its longer line
}

TEST_F(TestCanvasHoldsDrawing, ALongLabelBetweenNarrowBoxesIsWholeInThePictureAndInText) {
  const std::string drawn = svg(kCallers);
  std::smatch m;
  ASSERT_TRUE(std::regex_search(drawn, m, std::regex(R"re(<text class="pr-edge-label" x="(-?\d+))re"))) << drawn;
  const Box canvas = viewBox(drawn);
  EXPECT_LE(std::stod(m[1]) + 30 * charW(), canvas.x + canvas.w);  // its 30 characters
  EXPECT_NE(text(kCallers).find("via f · ⟳ · handed in by start"), std::string::npos) << text(kCallers);
}

TEST_F(TestCanvasHoldsDrawing, FramesNestedRoundTheFirstLaneAreInsideThePicture) {
  const std::string drawn = svg(kFrames);
  const Box canvas = viewBox(drawn);
  const std::regex rect(R"re(<g class="pr-frame[^>]*><title>[^<]*</title><rect x="(-?\d+)" y="0" width="(\d+)")re");
  int frames = 0;
  for (auto it = std::sregex_iterator(drawn.begin(), drawn.end(), rect); it != std::sregex_iterator(); ++it, ++frames) {
    EXPECT_GE(std::stod((*it)[1]), canvas.x);
    EXPECT_LE(std::stod((*it)[1]) + std::stod((*it)[2]), canvas.x + canvas.w);
  }
  EXPECT_EQ(frames, 3);
}

TEST_F(TestCanvasHoldsDrawing, ALongBranchConditionOfAFrameIsInsideThePicture) {
  const std::string drawn = svg(kDivider);
  std::smatch m;
  ASSERT_TRUE(std::regex_search(drawn, m, std::regex(R"re(<text class="pr-frame-cond" data-divider-row="\d+" data-y="\d+" x="(-?\d+)")re"))) << drawn;
  const Box canvas = viewBox(drawn);
  EXPECT_LE(std::stod(m[1]) + 52 * charW(), canvas.x + canvas.w)  // "[the second branch is taken when nothing else holds]"
      << "x " << m[1] << ", advance " << charW() << ", canvas " << canvas.x << " + " << canvas.w;
}

// @verifies VER-00367-2
TEST_F(TestCanvasHoldsDrawing, ASequenceThatIsTheWholeDocumentTakesTheDarkFrameColours) {
  // opened on its own or used as an image, nothing is above the drawing: each dark rule names it as the root too
  const std::string drawn = svg(kFrames);
  const std::string dark = "@media (prefers-color-scheme: dark) {";
  int rules = 0;
  for (std::size_t at = drawn.find(dark); at != std::string::npos; at = drawn.find(dark, at + 1), ++rules) {
    const std::string selector = drawn.substr(at + dark.size(), drawn.find('{', at + dark.size()) - at - dark.size());
    EXPECT_NE(selector.find(".pr-diagram:root:not([data-theme=\"light\"])"), std::string::npos) << selector;
  }
  EXPECT_GE(rules, 1);
}

}  // namespace
