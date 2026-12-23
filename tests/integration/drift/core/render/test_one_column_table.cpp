// @verifies VER-00361-1
#include <gtest/gtest.h>

#include <string>

#include "drift/core/emit/JsonSink.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

/// A table of one column (DS-778): its one column is the rows' labels under the corner, and no column follows. Before,
/// the SVG and the terminal drew nothing for it.
const std::string kOneColumn = R"J({"ir": 1, "title": "TB_One", "kind": "table", "nodes": [], "edges": [],
  "table": {"corner": "id", "columns": [], "rows": [
    {"label": "p@m::A", "title": "", "cells": []},
    {"label": "p@m::B", "title": "", "cells": []}]}})J";

/// What a consumer does: hands driftcore the JSON of a one-column table and draws it as SVG, as text and as cells.
class TestOneColumnTable : public ::testing::Test {
 protected:
  const drift::core::theme::Theme theme{sketch::palette()};
};

/// The table is drawn as one column: its heading and every row's label, in the SVG and in the terminal (DS-778).
TEST_F(TestOneColumnTable, IsDrawnAsItsHeadingAndTheRowsLabelsInTheSvgAndTheTerminal) {
  const auto doc = drift::core::render::IrDocument::parse(kOneColumn);
  EXPECT_TRUE(doc.drawnAsTable());
  const std::string text = drift::core::render::Text(theme, sketch::notation()).render(doc, false);
  for (const char* shown : {"id", "p@m::A", "p@m::B"}) EXPECT_NE(text.find(shown), std::string::npos) << shown << "\n" << text;
  EXPECT_LT(text.find("p@m::A"), text.find("p@m::B")) << "the rows in the order written";
  const std::string svg = drift::core::render::Svg(theme, sketch::notation()).render(doc);
  for (const char* shown : {">id<", ">p@m::A<", ">p@m::B<"}) EXPECT_NE(svg.find(shown), std::string::npos) << shown;
  drift::core::emit::JsonSink sink(false);
  drift::core::render::Text(theme, sketch::notation()).cells(doc, 0, sink);
  EXPECT_NE(sink.result().find("p@m::B"), std::string::npos) << "the cells a host draws hold it too";
}

/// A table with neither a column nor a row is still not drawn as one.
TEST_F(TestOneColumnTable, ATableWithNoColumnAndNoRowIsNotDrawnAsOne) {
  const auto doc = drift::core::render::IrDocument::parse(
      R"J({"ir": 1, "title": "TB_None", "kind": "table", "nodes": [], "edges": [], "table": {"corner": "id", "columns": [], "rows": []}})J");
  EXPECT_FALSE(doc.drawnAsTable());
}

}  // namespace
