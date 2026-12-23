// @verifies VER-00361-1
// @verifies VER-00367-2
#include <gtest/gtest.h>

#include <string>

#include "sketch/Palette.hpp"
#include "sketch/Notation.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Theme.hpp"
#include "drift/core/theme/Writers.hpp"

namespace {

/// The renderers read their style from the theme handed to them (DS-393): the stylesheets an SVG carries are what the
/// theme's writers write, the terminal colours each role with the theme's code, and a box grows by the theme's advance.
class TestThemeDrawings : public ::testing::Test {
 protected:
  const drift::core::theme::Theme theme{sketch::palette()};

  static drift::core::render::IrDocument document(const std::string& json) { return drift::core::render::IrDocument::parse(json); }
};

TEST_F(TestThemeDrawings, ADrawingCarriesTheStyleSheetItsThemeWrites) {
  const std::string svg = drift::core::render::Svg(theme, sketch::notation()).render(document(
      R"J({"ir": 1, "title": "t", "nodes": [{"id": "A", "kind": "box", "label": "A"}, {"id": "B", "kind": "box", "label": "B"}],
          "edges": [{"from": "A", "to": "B", "kind": "dependency"}]})J"));
  EXPECT_NE(svg.find("<style>" + drift::core::theme::SvgStyleSheet().write(theme) + "</style>"), std::string::npos);
}

TEST_F(TestThemeDrawings, ASequenceCarriesWhatItsThemeAddsForSequences) {
  const std::string svg = drift::core::render::Svg(theme, sketch::notation()).render(document(
      R"J({"ir": 1, "title": "s", "nodes": [{"id": "a", "kind": "lifeline", "label": "a"}, {"id": "b", "kind": "lifeline", "label": "b"}],
          "edges": [{"from": "a", "to": "b", "kind": "message", "label": "run()", "order": 0}]})J"));
  EXPECT_NE(svg.find(drift::core::theme::SvgStyleSheet().write(theme) + drift::core::theme::SequenceStyleSheet().write(theme)), std::string::npos);
}

TEST_F(TestThemeDrawings, TheTerminalDrawingColoursEachRoleAsItsThemeSays) {
  const std::string drawn = drift::core::render::Text(theme, sketch::notation()).render(
      document(R"J({"ir": 1, "title": "t", "nodes": [{"id": "A", "kind": "box", "label": "A"}, {"id": "B", "kind": "box", "label": "B"}],
                   "edges": [{"from": "A", "to": "B", "kind": "dependency", "label": "uses"}]})J"),
      true);
  EXPECT_NE(drawn.find("\x1b[" + theme.sgr(drift::core::theme::Role::name) + "m"), std::string::npos);
}

/// The old diff mark is gone (DS-880, ARCH-04): a document that still carries a change on a box, a relation or a
/// message is drawn as one without it, in the SVG and in the terminal.
// @verifies VER-00361-1
TEST_F(TestThemeDrawings, AnOldChangeMarkDrawsNothing) {
  const std::string boxes = R"J({"ir": 1, "title": "t", "nodes": [{"id": "A", "kind": "box", "label": "A", "refs": {"change": "added"}},
      {"id": "B", "kind": "box", "label": "B"}],
      "edges": [{"from": "A", "to": "B", "kind": "dependency", "label": "uses", "refs": {"change": "removed"}}]})J";
  const std::string lanes = R"J({"ir": 1, "title": "s", "nodes": [{"id": "a", "kind": "lifeline", "label": "a"}, {"id": "b", "kind": "lifeline", "label": "b"}],
      "edges": [{"from": "a", "to": "b", "kind": "message", "label": "run()", "order": 0, "refs": {"change": "renamed"}}]})J";
  for (const std::string& json : {boxes, lanes}) {
    const std::string svg = drift::core::render::Svg(theme, sketch::notation()).render(document(json));
    EXPECT_EQ(svg.find("pr-change-"), std::string::npos) << json;
    EXPECT_EQ(svg.find("pr-edge-change-"), std::string::npos) << json;
    EXPECT_EQ(svg.find("--pr-added"), std::string::npos) << json;
  }
  const std::string plain = drift::core::render::Text(theme, sketch::notation()).render(document(boxes), false);
  EXPECT_EQ(plain.find("- uses"), std::string::npos) << plain;
  EXPECT_NE(plain.find("uses"), std::string::npos) << plain;
  const std::string sequence = drift::core::render::Text(theme, sketch::notation()).render(document(lanes), false);
  EXPECT_EQ(sequence.find("> run()"), std::string::npos) << sequence;
}

// @verifies VER-00367-2
TEST_F(TestThemeDrawings, ABoxGrowsByTheThemesAdvanceForEachCharacter) {
  for (const auto sink : {drift::core::theme::Sink::svg, drift::core::theme::Sink::text}) {
    const drift::core::theme::Measures m = theme.measures(sink);
    const drift::core::render::Layout layout(sink == drift::core::theme::Sink::svg ? drift::core::render::Metrics::svg(m) : drift::core::render::Metrics::text(m),
                                    sketch::notation());
    const auto box = [](const std::string& label) {
      drift::core::render::IrNode n;
      n.id = label;
      n.kind = "box";
      n.label = label;
      return n;
    };
    EXPECT_EQ(layout.sizeOf(box("abcdefghijklmnopqrstuvwxyz")).w - layout.sizeOf(box("abcdefghijklmnopqrstuvwxy")).w, m.advance);
  }
}

}  // namespace
