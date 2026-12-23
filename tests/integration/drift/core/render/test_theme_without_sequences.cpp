// @verifies VER-00400-1
#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "sketch/Notation.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

/// A language that draws no sequence hands the SVG drawing a theme without the frame tokens a sequence reads, and
/// its graphs are drawn all the same; only a sequence is refused (DS-560, found by driftcause M13b, DS-559).
class TestThemeWithoutSequences : public ::testing::Test {
 protected:
  /// driftcore's plain palette without its frame tokens.
  static drift::core::theme::Palette withoutSequences() {
    const auto plain = drift::core::theme::Palette::plain();
    std::vector<drift::core::theme::Token> tokens;
    for (const auto& t : plain.tokens())
      if (t.name.rfind("frame-", 0) != 0) tokens.push_back(t);
    return drift::core::theme::Palette(tokens, plain.pages(), plain.drawingStyleSheet(), plain.badges(), plain.abstractBadge(),
                                       plain.abstractKinds());
  }
  const drift::core::theme::Theme theme_{withoutSequences()};
};

TEST_F(TestThemeWithoutSequences, AThemeWithNoSequencePaletteDrawsAGraph) {
  const std::string svg = drift::core::render::Svg(theme_, sketch::notation())
                              .render(drift::core::render::IrDocument::parse(
                                  R"J({"ir": 1, "title": "Kin", "kind": "class",
                                       "nodes": [{"id": "p@m::Base", "kind": "box", "label": "Base", "classifier": "class"},
                                                 {"id": "p@m::Child", "kind": "box", "label": "Child", "classifier": "class"}],
                                       "edges": [{"from": "p@m::Child", "to": "p@m::Base", "kind": "inheritance"}]})J"));
  EXPECT_EQ(svg.rfind("<svg", 0), 0u) << svg.substr(0, 80);
  EXPECT_NE(svg.find("data-id=\"p@m::Base\""), std::string::npos);
  EXPECT_NE(svg.find("data-id=\"p@m::Child\""), std::string::npos);
}

TEST_F(TestThemeWithoutSequences, AThemeWithNoSequencePaletteRefusesASequence) {
  const drift::core::render::Svg drawing(theme_, sketch::notation());
  const auto sequence = drift::core::render::IrDocument::parse(
      R"J({"ir": 1, "title": "s", "nodes": [{"id": "a", "kind": "lifeline", "label": "a"}, {"id": "b", "kind": "lifeline", "label": "b"}],
          "edges": [{"from": "a", "to": "b", "kind": "message", "label": "go", "order": 0}]})J");
  try {
    drawing.render(sequence);
    ADD_FAILURE() << "a sequence was drawn with no sequence palette";
  } catch (const std::logic_error& e) {
    EXPECT_NE(std::string(e.what()).find("frame-"), std::string::npos) << e.what();
  }
}

}  // namespace
