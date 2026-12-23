#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

/// What a consumer does: hands driftcore the JSON of a drawing and asks for it as SVG and as text. A drawing that
/// cannot be drawn is refused by both with the same words; "" when both draw it.
class TestRefusedDrawings : public ::testing::Test {
 protected:
  const drift::core::theme::Theme theme{sketch::palette()};

  std::string said(const std::string& json) const {
    std::string svgSaid, textSaid;
    try {
      (void)drift::core::render::Svg(theme, sketch::notation()).render(drift::core::render::IrDocument::parse(json));
    } catch (const std::invalid_argument& e) {
      svgSaid = e.what();
    }
    try {
      (void)drift::core::render::Text(theme, sketch::notation()).render(drift::core::render::IrDocument::parse(json), false);
    } catch (const std::invalid_argument& e) {
      textSaid = e.what();
    }
    EXPECT_EQ(svgSaid, textSaid) << json;
    return svgSaid;
  }

  /// A sequence of two lifelines and three messages, the last at `last`, inside one frame from `start` to `end`
  /// with a divider at `divider`.
  static std::string sequence(int last, int start, int end, int divider) {
    return R"J({"ir": 1, "title": "s", "nodes": [{"id": "a", "kind": "lifeline", "label": "User"},
                {"id": "b", "kind": "lifeline", "label": "Shop"},
                {"id": "f", "kind": "frame", "label": "alt ready", "span": [)J" +
           std::to_string(start) + ", " + std::to_string(end) + R"J(], "dividers": [{"at": )J" + std::to_string(divider) +
           R"J(, "label": "else"}]}],
              "edges": [{"from": "a", "to": "b", "kind": "message", "label": "buy()", "order": 0},
                        {"from": "a", "to": "b", "kind": "message", "label": "look()", "order": 1},
                        {"from": "a", "to": "b", "kind": "message", "label": "pay()", "order": )J" +
           std::to_string(last) + "}]}";
  }
};

/// REQ-00840-1: a sequence that puts a message, a frame or a divider at a row with no message is refused, and says
/// which row; the same sequence with its rows right is drawn.
// @verifies VER-00840-1
TEST_F(TestRefusedDrawings, ASequenceWithARowWhereNoMessageIsDrawnIsRefusedByBothRenderers) {
  EXPECT_EQ(said(sequence(2, 0, 2, 1)), "");
  EXPECT_EQ(said(sequence(-1, 0, 1, 1)), "a message of a sequence is at row -1, and its document has 3 edges");
  EXPECT_EQ(said(sequence(7, 0, 1, 1)), "a message of a sequence is at row 7, and its document has 3 edges");
  EXPECT_EQ(said(sequence(2, 0, 5, 1)), "the end of a frame of a sequence is at row 5, where it draws no message");
  EXPECT_EQ(said(sequence(2, 0, 2, 9)), "a divider of a frame of a sequence is at row 9, where it draws no message");
  EXPECT_EQ(said(sequence(2, 2, 0, 1)), "a frame of a sequence ends before it starts");
}

/// REQ-00842-1: two boxes that hold each other are refused, and the box is named; a box that names itself or a
/// missing box as its parent is drawn at the top.
// @verifies VER-00842-1
TEST_F(TestRefusedDrawings, BoxesThatHoldEachOtherAreRefusedByBothRenderers) {
  EXPECT_EQ(said(R"({"ir": 1, "nodes": [{"id": "a", "kind": "container", "label": "A", "parent": "b"},
                                        {"id": "b", "kind": "container", "label": "B", "parent": "a"}]})"),
            "the box \"a\" is inside itself, through its parents");
  EXPECT_EQ(said(R"({"ir": 1, "nodes": [{"id": "a", "kind": "box", "label": "A", "parent": "a"},
                                        {"id": "b", "kind": "box", "label": "B", "parent": "none"}]})"),
            "");
}

/// REQ-00845-1: JSON whose values have the wrong type is refused in words about the drawing, never in the JSON
/// library's words; a text that is not JSON at all is refused as before.
// @verifies VER-00845-1
TEST_F(TestRefusedDrawings, JsonOfTheWrongShapeIsRefusedInWordsAboutTheDrawing) {
  for (const char* json : {R"({"nodes": [3]})", R"({"nodes": [{"id": "a", "abstract": "yes"}]})",
                           R"({"edges": [{"from": "a", "order": "one"}]})", R"({"table": []})"}) {
    std::string message;
    try {
      (void)drift::core::render::IrDocument::parse(json);
    } catch (const std::invalid_argument& e) {
      message = e.what();
    }
    EXPECT_EQ(message.rfind("not a render-IR drawing: ", 0), 0u) << json << " -> " << message;
    EXPECT_EQ(message.find("json.exception"), std::string::npos) << message;
  }
  EXPECT_ANY_THROW((void)drift::core::render::IrDocument::parse("{not json"));  // refused as before, by the JSON reader
  EXPECT_EQ(said(R"({"ir": 1, "nodes": [{"id": "a", "kind": "box", "label": "A"}]})"), "");
}

}  // namespace
