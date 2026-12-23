#include <gtest/gtest.h>

#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

/// A sequence's fold mark is shown only where the drawing can fold (DS-865): its own script marks the drawing as wired
/// when it runs. A picture whose script does not run (an img, a page that inserts the drawing as text) shows no mark.
// @verifies VER-00876-1
TEST(TestFoldMark, TheMarkShowsOnlyOnceTheDrawingsScriptHasRun) {
  const drift::core::theme::Theme theme{drift::core::theme::Palette::plain()};
  drift::core::render::Notation notation;
  notation.shape("lifeline", drift::core::render::Notation::Shape::lane);  // what draws a sequence
  const std::string doc = R"J({"ir": 1, "title": "t", "kind": "sequence",
    "nodes": [{"id": "a", "kind": "lifeline", "label": "a"}, {"id": "b", "kind": "lifeline", "label": "b"}],
    "edges": [{"from": "a", "to": "b", "kind": "message", "label": "run()", "order": 0, "refs": {"span": "1-1"}},
              {"from": "b", "to": "a", "kind": "message", "label": "step()", "order": 1}]})J";
  const std::string svg = drift::core::render::Svg(theme, notation).render(drift::core::render::IrDocument::parse(doc));
  ASSERT_NE(svg.find("class=\"pr-toggle pr-toggle-open\""), std::string::npos);  // the mark is written
  ASSERT_NE(svg.find("pr-sequence"), std::string::npos);
  EXPECT_NE(svg.find(".pr-diagram .pr-toggle { fill: var(--pr-muted); font-size: 10px; display: none; }"), std::string::npos);
  EXPECT_NE(svg.find(".pr-diagram[data-wired] .pr-toggle-open { display: inline; }"), std::string::npos);
  EXPECT_NE(svg.find("root.dataset.wired = '1';"), std::string::npos);  // what the script sets when it runs
}

}  // namespace
