// @verifies VER-00849-1
#include <gtest/gtest.h>

#include <algorithm>
#include <cstdio>
#include <sstream>
#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/text/Text.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

/// REQ-00849-1 (DS-852), the way a consumer draws with -w: a sequence with long messages and a table with long cells,
/// bounded, are no wider than the bound, as text and as SVG, and keep every word they say.
class TestKeepsWithinWidth : public ::testing::Test {
 protected:
  const drift::core::theme::Theme theme{sketch::palette()};

  static constexpr const char* kLong = "validate the whole basket of the customer with its items and coupons, then reserve stock in every warehouse";

  static std::string sequence() {
    return std::string(R"J({"ir": 1, "title": "s", "nodes": [{"id": "a", "kind": "lifeline", "label": "User"},
                {"id": "b", "kind": "lifeline", "label": "Shop"}, {"id": "c", "kind": "lifeline", "label": "Stock"}],
              "edges": [{"from": "a", "to": "b", "kind": "message", "label": ")J") +
           kLong + R"J(", "order": 0},
                        {"from": "b", "to": "b", "kind": "message", "label": ")J" + kLong + R"J(", "order": 1},
                        {"from": "b", "to": "c", "kind": "message", "label": "ok", "order": 2}]})J";
  }
  static std::string table() {
    std::string row = R"J({"label": "REQ-1", "cells": [)J";
    for (int c = 0; c < 4; ++c) row += std::string(c ? ", " : "") + R"J({"text": "the renderer shall keep a long cell within the width it is given"})J";
    row += "]}";
    return R"J({"ir": 1, "title": "t", "table": {"corner": "id", "columns": ["one", "two", "three", "four"], "rows": [)J" + row + "]}}";
  }
  /// The widest line of a text drawing, in characters.
  static std::size_t widest(const std::string& drawn) {
    std::istringstream in(drawn);
    std::size_t most = 0;
    for (std::string line; std::getline(in, line);) most = std::max(most, drift::core::text::characters(line));
    return most;
  }
  static int svgWidth(const std::string& drawn) {
    const std::size_t at = drawn.find("viewBox=\"");
    int x = 0, y = 0, w = 0;
    return at != std::string::npos && std::sscanf(drawn.c_str() + at, "viewBox=\"%d %d %d", &x, &y, &w) == 3 ? w : -1;
  }
  /// Every word of `said` is in `drawn`.
  static bool keepsWords(const std::string& drawn, const std::string& said) {
    std::istringstream in(said);
    for (std::string word; in >> word;)
      if (drawn.find(drift::core::text::escapeXml(word)) == std::string::npos) return false;
    return true;
  }
};

TEST_F(TestKeepsWithinWidth, ABoundedSequenceWrapsItsLongMessagesAndKeepsWithinTheWidth) {
  const auto doc = drift::core::render::IrDocument::parse(sequence());
  const drift::core::render::Text text(theme, sketch::notation());
  ASSERT_GT(widest(text.render(doc, false)), 80u) << "the sequence must be wider than the bound to start with";
  const std::string bounded = text.render(doc, false, 80);
  EXPECT_LE(widest(bounded), 80u) << bounded;
  EXPECT_TRUE(keepsWords(bounded, kLong)) << bounded;
  EXPECT_EQ(text.render(doc, false, 400), text.render(doc, false)) << "a bound the drawing already keeps changes nothing";
  const drift::core::render::Svg svg(theme, sketch::notation());
  const std::string drawn = svg.render(doc, 640);
  EXPECT_GT(svgWidth(svg.render(doc)), 640);
  EXPECT_LE(svgWidth(drawn), 640);
  EXPECT_TRUE(keepsWords(drawn, kLong));
}

/// A word no wrap can narrow holds the drawing wide: the other labels wrap only as far as that width, not further.
TEST_F(TestKeepsWithinWidth, ALabelWrapsNoNarrowerThanALongWordBesideItAllows) {
  const std::string word = "aVeryLongResultNameThatGoesOnAndOnForeverAndEver";  // 48 characters, one word
  const auto doc = drift::core::render::IrDocument::parse(
      std::string(R"J({"ir": 1, "title": "s", "nodes": [{"id": "a", "kind": "lifeline", "label": "A"}, {"id": "b", "kind": "lifeline", "label": "B"}],
          "edges": [{"from": "a", "to": "b", "kind": "message", "label": ")J") + kLong + R"J(", "order": 0},
                    {"from": "b", "to": "a", "kind": "message", "label": ")J" + word + R"J(", "order": 1}]})J");
  const drift::core::render::Text text(theme, sketch::notation());
  const std::string bounded = text.render(doc, false, 40);
  EXPECT_NE(bounded.find(word), std::string::npos);
  std::istringstream in(bounded);
  std::size_t lines = 0;
  for (std::string line; std::getline(in, line);)
    for (const char* w : {"validate", "basket", "customer", "items", "coupons", "reserve", "stock", "warehouse"})
      if (line.find(w) != std::string::npos) {
        ++lines;
        break;
      }
  // its 107 characters at the long word's 48 take three lines; wrapped further they would take more
  EXPECT_EQ(lines, 3u) << bounded;
}

/// A frame's long condition wraps like a message (DS-904): the frame's header takes the lines, and the drawing keeps
/// within the bound with every word of the condition.
TEST_F(TestKeepsWithinWidth, ABoundedFrameWrapsItsLongConditionAndKeepsWithinTheWidth) {
  const std::string condition = "the condition is a whole sentence that explains at length, with commas, why this branch would ever be taken";
  const auto doc = drift::core::render::IrDocument::parse(
      std::string(R"J({"ir": 1, "title": "s", "nodes": [{"id": "a", "kind": "lifeline", "label": "User"}, {"id": "b", "kind": "lifeline", "label": "Shop"},
            {"id": "f", "kind": "frame", "classifier": "opt", "label": "opt )J") + condition + R"J(", "span": [1, 1]}],
          "edges": [{"from": "a", "to": "b", "kind": "message", "label": "order", "order": 0},
                    {"from": "b", "to": "a", "kind": "message", "label": "ok", "order": 1}]})J");
  const drift::core::render::Text text(theme, sketch::notation());
  ASSERT_GT(widest(text.render(doc, false)), 80u) << "the frame's condition must make the drawing wider than the bound";
  const std::string bounded = text.render(doc, false, 80);
  EXPECT_LE(widest(bounded), 80u) << bounded;
  EXPECT_TRUE(keepsWords(bounded, condition)) << bounded;
  EXPECT_EQ(text.render(doc, false, 400), text.render(doc, false)) << "a bound the drawing already keeps changes nothing";
  const drift::core::render::Svg svg(theme, sketch::notation());
  const std::string drawn = svg.render(doc, 640);
  EXPECT_GT(svgWidth(svg.render(doc)), 640);
  EXPECT_LE(svgWidth(drawn), 640);
  EXPECT_TRUE(keepsWords(drawn, condition));
}

TEST_F(TestKeepsWithinWidth, ABoundedTableWrapsItsCellsAndKeepsWithinTheWidth) {
  const auto doc = drift::core::render::IrDocument::parse(table());
  const drift::core::render::Text text(theme, sketch::notation());
  ASSERT_GT(widest(text.render(doc, false)), 80u) << "the table must be wider than the bound to start with";
  const std::string bounded = text.render(doc, false, 80);
  EXPECT_LE(widest(bounded), 80u) << bounded;
  EXPECT_TRUE(keepsWords(bounded, "the renderer shall keep a long cell within the width it is given")) << bounded;
  EXPECT_EQ(text.render(doc, false, 400), text.render(doc, false));
  const drift::core::render::Svg svg(theme, sketch::notation());
  EXPECT_GT(svgWidth(svg.render(doc)), 640);
  EXPECT_LE(svgWidth(svg.render(doc, 640)), 640);
}

}  // namespace
