#include <gtest/gtest.h>

#include <string>

#include "drift/core/render/Figure.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

/// Two boxes and the edge between them. The words are the test's own: driftcore knows no language.
const char* const kTwoBoxes = R"J({"ir": 1, "title": "edge", "kind": "class",
  "nodes": [{"id": "a", "kind": "box", "label": "A"}, {"id": "b", "kind": "box", "label": "B"}],
  "edges": [{"from": "a", "to": "b", "kind": "link"}]})J";

/// The text drawing of an edge reads only the points of its route (REQ-00305-1).
class TestEdgeRoutes : public ::testing::Test {
 protected:
  const drift::core::theme::Theme theme_{drift::core::theme::Palette::plain()};
  const drift::core::render::Notation notation_;
};

/// A route that starts with a zero-length segment is a corner at its start: the corner takes no point before the
/// route's first, and the line runs on to the target (DS-716). Under ASan the read before it failed this test.
// @verifies VER-00323-1
TEST_F(TestEdgeRoutes, ARouteThatStartsWithAZeroLengthSegmentIsDrawnFromItsOwnPoints) {
  drift::core::render::Figure figure;
  figure.owned = drift::core::render::IrDocument::parse(kTwoBoxes);
  figure.layout.routes[0].points = {{0, 0}, {0, 0}, {6, 0}};
  const std::string text = drift::core::render::Text(theme_, notation_).draw(figure, false);
  EXPECT_NE(text.find("\xE2\x94\x80\xE2\x94\x80\xE2\x94\x80"), std::string::npos) << text;  // ───: the line to the target
}

}  // namespace
