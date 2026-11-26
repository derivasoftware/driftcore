#include <gtest/gtest.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "driftspec/Palette.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/render/Notation.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

using Tip = drift::core::render::Notation::Tip;

/// A causal language's notation (DS-525): cause to effect downwards; an undirected edge orders the layers too; a
/// bidirected one (a latent confounder, an association) orders none, and is routed anyway.
drift::core::render::Notation causal() {
  drift::core::render::Notation n;
  n.shape("node", drift::core::render::Notation::Shape::capsule).shape("latent", drift::core::render::Notation::Shape::capsule);
  n.edge("directed", {Tip::arrow, Tip::arrow, false, false, false, false, false});
  n.edge("undirected", {Tip::none, Tip::none, false, false, false, false, false});
  n.edge("bidirected", {Tip::arrow, Tip::arrow, true, false, false, true, true});
  return n;
}

/// causa's example wage-g0 (examples/render), with two bidirected edges added: parent_educ to wage across the layers,
/// and ability to region in one row with parent_educ between them.
const char* const kWageWithBows = R"({"ir":1,"title":"wage-bows","kind":"dag","nodes":[
  {"id":"ability","kind":"latent","label":"ability","classifier":"confounder"},
  {"id":"educ","kind":"node","label":"education","classifier":"exposure"},
  {"id":"exper","kind":"node","label":"experience","classifier":"cause"},
  {"id":"wage","kind":"node","label":"wage","classifier":"outcome"},
  {"id":"parent_educ","kind":"node","label":"parents' education","classifier":"instrument"},
  {"id":"region","kind":"node","label":"region","classifier":"confounder"},
  {"id":"occupation","kind":"node","label":"occupation","classifier":"mediator"},
  {"id":"union","kind":"node","label":"union membership","classifier":"consequence"}],
 "edges":[{"from":"ability","to":"educ","kind":"directed"},{"from":"ability","to":"wage","kind":"directed"},
  {"from":"parent_educ","to":"educ","kind":"directed"},{"from":"educ","to":"occupation","kind":"directed"},
  {"from":"occupation","to":"wage","kind":"directed"},{"from":"educ","to":"wage","kind":"directed"},
  {"from":"exper","to":"wage","kind":"directed"},{"from":"region","to":"educ","kind":"directed"},
  {"from":"region","to":"wage","kind":"directed"},{"from":"educ","to":"union","kind":"directed"},
  {"from":"wage","to":"union","kind":"directed"},{"from":"region","to":"exper","kind":"undirected"},
  {"from":"parent_educ","to":"wage","kind":"bidirected"},{"from":"ability","to":"region","kind":"bidirected"}]})";

const drift::core::theme::Theme kTheme{driftspec::palette()};

drift::core::render::LayoutResult placed(const drift::core::render::IrDocument& doc) {
  static const drift::core::render::Notation notation = causal();
  return drift::core::render::Layout(drift::core::render::Metrics::svg(kTheme.measures(drift::core::theme::Sink::svg)), notation).place(doc, 0, true);
}

/// The rows of a placement, top to bottom, each left to right, by node id.
std::vector<std::vector<std::string>> rows(const drift::core::render::LayoutResult& lay) {
  std::map<int, std::vector<std::pair<int, std::string>>> byY;
  for (const auto& p : lay.placed) byY[p.rect.y].push_back({p.rect.x, p.node->id});
  std::vector<std::vector<std::string>> out;
  for (auto& row : byY) {
    std::sort(row.second.begin(), row.second.end());
    out.push_back({});
    for (const auto& cell : row.second) out.back().push_back(cell.second);
  }
  return out;
}

/// An edge that orders no layer bends no hierarchy: every box keeps its row and its place in it, as without the edge,
/// and the rows are the ones causa draws the same graph in (DS-525). It may widen a gap, by the lane its own jog runs
/// in, as any edge crossing it does.
TEST(TestEdgesOutsideLayers, AnEdgeThatOrdersNoLayerKeepsEveryBoxInItsRowAndTheRowsAreCausas) {
  const auto withBows = drift::core::render::IrDocument::parse(kWageWithBows);
  auto without = withBows;
  without.edges.erase(std::remove_if(without.edges.begin(), without.edges.end(),
                                     [](const drift::core::render::IrEdge& e) { return e.kind == "bidirected"; }),
                      without.edges.end());
  const auto a = placed(withBows), b = placed(without);
  ASSERT_EQ(a.placed.size(), b.placed.size());
  EXPECT_EQ(rows(a), rows(b));
  // causa 0.1's render of the same graph (examples/render/wage-g0 with the two edges): its rows, left to right
  const std::vector<std::vector<std::string>> causa = {
      {"ability", "parent_educ", "region"}, {"educ", "exper"}, {"occupation"}, {"wage"}, {"union"}};
  EXPECT_EQ(rows(a), causa);
  // the control: the same edges ordering the layers bend the hierarchy, and the rows are no longer causa's
  drift::core::render::Notation ordering = causal();
  ordering.edge("bidirected", {Tip::arrow, Tip::arrow, true, false, false, true, false});
  const auto bent = drift::core::render::Layout(drift::core::render::Metrics::svg(kTheme.measures(drift::core::theme::Sink::svg)), ordering).place(withBows, 0, true);
  EXPECT_NE(rows(bent), causa);
}

/// It is routed all the same: across the layers like a long edge, and between two boxes of one row with another
/// between them, round underneath (DS-525).
TEST(TestEdgesOutsideLayers, AnEdgeThatOrdersNoLayerIsRoutedAndGoesRoundWhatLiesBetween) {
  const auto doc = drift::core::render::IrDocument::parse(kWageWithBows);
  const auto lay = placed(doc);
  std::map<std::string, drift::core::render::Rect> box;
  for (const auto& p : lay.placed) box[p.node->id] = p.rect;
  for (std::size_t i = 0; i < doc.edges.size(); ++i) EXPECT_TRUE(lay.routes.count(i)) << doc.edges[i].from << " - " << doc.edges[i].to;
  const auto& across = lay.routes.at(12).points;  // parent_educ to wage
  EXPECT_GE(across.size(), 2u);
  EXPECT_LT(across.front().y, across.back().y);  // from the upper row down to the lower
  const auto& row = lay.routes.at(13).points;  // ability to region, parent_educ between them
  const int bottomOfRow = box["ability"].y + box["ability"].h;
  int lowest = 0;
  for (const auto& p : row) lowest = std::max(lowest, p.y);
  EXPECT_GT(lowest, bottomOfRow);  // it leaves the row underneath, never through parent_educ
  EXPECT_EQ(row.front().y, bottomOfRow);
  EXPECT_EQ(row.back().y, box["region"].y + box["region"].h);
}

}  // namespace
