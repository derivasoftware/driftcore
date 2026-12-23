// @verifies VER-01571-1
#include <gtest/gtest.h>

#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace {

/// A table whose first row names what it stands for and whose second names nothing (DS-921).
const std::string kTable = R"J({"ir": 1, "title": "TB_Reqs", "kind": "table", "nodes": [], "edges": [],
  "table": {"corner": "requirement", "columns": ["title"], "rows": [
    {"label": "REQ-1", "title": "", "id": "REQ-00001-1", "cells": [{"text": "sell an item", "kind": "", "title": ""}]},
    {"label": "REQ-2", "title": "", "cells": [{"text": "refuse an item", "kind": "", "title": ""}]}]}})J";

/// What a consumer does: hands driftcore the JSON of a table and draws it as SVG.
class TestTableRowIdentity : public ::testing::Test {
 protected:
  const drift::core::theme::Theme theme{sketch::palette()};
  std::string draw(const std::string& json) const {
    return drift::core::render::Svg(theme, sketch::notation()).render(drift::core::render::IrDocument::parse(json));
  }
};

/// The row's heading and its cells are in one group that carries the row's id, so what lights the id lights the row.
TEST_F(TestTableRowIdentity, ARowThatNamesWhatItStandsForIsDrawnInAGroupCarryingItsId) {
  const std::string svg = draw(kTable);
  const auto open = svg.find("<g class=\"pr-row\" data-id=\"REQ-00001-1\">");
  ASSERT_NE(open, std::string::npos) << svg;
  const auto close = svg.find("</g>\n</g>\n", open);  // the row's last cell, then the row
  ASSERT_NE(close, std::string::npos);
  const std::string row = svg.substr(open, close - open);
  EXPECT_NE(row.find(">REQ-1<"), std::string::npos) << "its heading";
  EXPECT_NE(row.find(">sell an item<"), std::string::npos) << "its cell";
  EXPECT_EQ(row.find(">REQ-2<"), std::string::npos) << "and nothing of the next row";
}

/// A row that names nothing is drawn as before: outside any group, and the same as a table that names no row.
TEST_F(TestTableRowIdentity, ARowThatNamesNothingIsDrawnAsBefore) {
  const std::string svg = draw(kTable);
  EXPECT_EQ(svg.find("data-id=\"\""), std::string::npos) << "no empty identity";
  EXPECT_EQ(svg.find("pr-row"), svg.rfind("pr-row")) << "one row group: the second row is in none";
  std::string unnamed = kTable;
  unnamed.erase(unnamed.find("\"id\": \"REQ-00001-1\", "), std::string("\"id\": \"REQ-00001-1\", ").size());
  const std::string before = draw(unnamed);
  EXPECT_EQ(before.find("pr-row"), std::string::npos);
  std::string stripped = svg;
  stripped.erase(stripped.find("<g class=\"pr-row\" data-id=\"REQ-00001-1\">\n"),
                 std::string("<g class=\"pr-row\" data-id=\"REQ-00001-1\">\n").size());
  stripped.erase(stripped.find("</g>\n", stripped.find(">sell an item<")), std::string("</g>\n").size());
  EXPECT_EQ(stripped, before) << "the group is all that the id adds";
}

}  // namespace
