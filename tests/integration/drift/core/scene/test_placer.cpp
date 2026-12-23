// @verifies VER-01726-1
#include <gtest/gtest.h>

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include "drift/core/scene/Cascade.hpp"
#include "drift/core/scene/Placer.hpp"
#include "drift/core/scene/StyleSheet.hpp"

namespace {

using drift::core::layout::Box;
using drift::core::scene::Measures;
using drift::core::scene::Node;
using drift::core::scene::PlacedScene;
using drift::core::scene::Placer;
using drift::core::scene::PlacementProfile;
using drift::core::scene::SceneDocument;
using drift::core::scene::SizeRule;

/// The core places a scene from each node's parent, the tool's order and the measures, after the size rules
/// (DS-1334): scenes made by hand, measured as a tool would, with a profile whose units are 22 to the first row, a row
/// every 11, 6 below the last and 150 to 430 wide.
class TestPlacer : public ::testing::Test {
 protected:
  SceneDocument doc;
  PlacementProfile profile;

  TestPlacer() {
    profile.iface.fixedW = 360;
    profile.iface.head = 56;
    profile.package = {60, 90, 60, 60, 70, 1.6, 0, 300, 130, 20};
    profile.module = {24, 46, 24, 24, 22, 1.5, 260};
    profile.room = {0, 56, 0, 0, 0, 1, 0};
  }

  int add(const std::string& id, const std::string& kind, const std::string& parent, Measures m = {},
          const std::string& visibility = "+") {
    Node n;
    n.id = id;
    n.kind = kind;
    n.parent = parent;
    n.label = id;
    n.visibility = visibility;
    n.measures = m;
    doc.nodes.push_back(n);
    return static_cast<int>(doc.nodes.size()) - 1;
  }
  int unit(const std::string& id, const std::string& parent, double head = 100) { return add(id, "unit", parent, {head}); }
  int row(const std::string& id, const std::string& parent, double text = 100, double name = 50, const std::string& vis = "+") {
    return add(id, "row", parent, {0, text, name}, vis);
  }
  PlacedScene place(const std::vector<SizeRule>& rules = {}) const { return Placer(doc, profile).place(rules); }

  static bool inside(const Box& in, const Box& out) {
    return in.x >= out.x && in.y >= out.y && in.x + in.w <= out.x + out.w && in.y + in.h <= out.y + out.h;
  }
};

TEST_F(TestPlacer, AUnitIsAsWideAsItsHeadOrWidestRowWithinTheProfilesBounds) {
  add("m", "module", "");
  const int rows = unit("m::Rows", "m", 200);
  row("m::Rows#a", "m::Rows", 180);
  row("m::Rows#b", "m::Rows", 250);
  const int narrow = unit("m::Narrow", "m", 100);
  row("m::Narrow#a", "m::Narrow", 50);
  const int wide = unit("m::Wide", "m", 900);
  const PlacedScene p = place();
  EXPECT_DOUBLE_EQ(p.boxes[rows].w, 250);
  EXPECT_DOUBLE_EQ(p.boxes[narrow].w, 150);
  EXPECT_DOUBLE_EQ(p.boxes[wide].w, 430);
}

TEST_F(TestPlacer, AUnitIsAsTallAsItsHeadItsRowsAndTheRoomBelow) {
  add("m", "module", "");
  const int u = unit("m::U", "m");
  const int a = row("m::U#a", "m::U");
  row("m::U#b", "m::U");
  const int c = row("m::U#c", "m::U");
  const int padded = add("m::P", "unit", "m", {100, 0, 0, 10});
  row("m::P#a", "m::P");
  const PlacedScene p = place();
  EXPECT_DOUBLE_EQ(p.boxes[u].h, 22 + 3 * 11 + 6);
  EXPECT_DOUBLE_EQ(p.boxes[a].y, p.boxes[u].y + 22);
  EXPECT_DOUBLE_EQ(p.boxes[c].y, p.boxes[u].y + 22 + 2 * 11);
  EXPECT_DOUBLE_EQ(p.boxes[a].w, p.boxes[u].w);
  EXPECT_DOUBLE_EQ(p.boxes[padded].h, 22 + 11 + 10);
}

TEST_F(TestPlacer, TheChildrenKeepTheToolsOrderWhenHeightsAreEqual) {
  profile.module.atLeast = 1000;  // room for both on one shelf
  add("m", "module", "");
  const int b = unit("m::B", "m");
  const int a = unit("m::A", "m");
  const PlacedScene p = place();
  EXPECT_DOUBLE_EQ(p.boxes[b].y, p.boxes[a].y);
  EXPECT_LT(p.boxes[b].x, p.boxes[a].x);  // B first, as the tool gave it, though A sorts first by name
}

TEST_F(TestPlacer, ABaseSitsAboveWhatInheritsFromItInOneContainer) {
  profile.module.atLeast = 1000;  // room for every block on one shelf
  add("m", "module", "");
  const int heir = unit("m::Heir", "m");
  const int base = unit("m::Base", "m");
  const int other = unit("m::Other", "m");
  doc.links.push_back({"m::Heir", "m::Base", "inherits", 1, "", {}});
  const PlacedScene p = place();
  EXPECT_GE(p.boxes[heir].y, p.boxes[base].y + p.boxes[base].h + profile.treeDrop);
  EXPECT_DOUBLE_EQ(p.boxes[other].y, p.boxes[base].y);  // the tree first, the other unit beside it
  EXPECT_GT(p.boxes[other].x, p.boxes[base].x);
  profile.trees = false;
  const PlacedScene flat = place();
  EXPECT_DOUBLE_EQ(flat.boxes[heir].y, flat.boxes[base].y);
}

TEST_F(TestPlacer, APackagesInterfacesSitOnItsLeftBorder) {
  const int pkg = add("p", "package", "");
  const int port = add("p::IPort", "interface", "p", {120});
  add("p::m", "module", "p");
  unit("p::m::U", "p::m");
  const PlacedScene p = place();
  EXPECT_DOUBLE_EQ(p.boxes[port].w, 360);
  EXPECT_DOUBLE_EQ(p.boxes[port].x, p.boxes[pkg].x - 360.0 / 2);
  EXPECT_DOUBLE_EQ(p.boxes[port].y, p.boxes[pkg].y + 130);
}

TEST_F(TestPlacer, ANestedModuleKeepsRoomAboveIt) {
  profile.roomForModules = true;
  const int outer = add("m", "module", "");
  const int inner = add("m::n", "module", "m");
  unit("m::n::U", "m::n");
  const PlacedScene p = place();
  EXPECT_GE(p.boxes[inner].y, p.boxes[outer].y + profile.module.top + profile.room.top);
  EXPECT_TRUE(inside(p.boxes[inner], p.boxes[outer]));
}

TEST_F(TestPlacer, TwoRowsOfOneIdentityAreTwoBoxes) {
  add("m", "module", "");
  unit("m::U", "m");
  const int first = row("m::U#owns", "m::U");
  const int second = row("m::U#owns", "m::U");
  const PlacedScene p = place();
  ASSERT_TRUE(p.shown[first]);
  ASSERT_TRUE(p.shown[second]);
  EXPECT_DOUBLE_EQ(p.boxes[second].y, p.boxes[first].y + 11);
}

TEST_F(TestPlacer, EveryBoxLandsInsideItsParentAndTheWorldHoldsThemAll) {
  add("p", "package", "");
  add("p::IPort", "interface", "p", {120});
  add("p::m", "module", "p");
  for (const char* u : {"p::m::A", "p::m::B", "p::m::C"}) {
    unit(u, "p::m");
    row(std::string(u) + "#x", u, 200);
  }
  add("q", "package", "");
  add("q::m", "module", "q");
  unit("q::m::D", "q::m");
  const PlacedScene p = place();
  for (std::size_t i = 0; i < doc.nodes.size(); ++i) {
    ASSERT_TRUE(p.shown[i]) << doc.nodes[i].id;
    EXPECT_TRUE(inside(p.boxes[i], p.world)) << doc.nodes[i].id;
    if (doc.nodes[i].parent.empty() || doc.nodes[i].kind == "interface") continue;
    for (std::size_t j = 0; j < doc.nodes.size(); ++j)
      if (doc.nodes[j].id == doc.nodes[i].parent) EXPECT_TRUE(inside(p.boxes[i], p.boxes[j])) << doc.nodes[i].id;
  }
}

// @verifies VER-01727-1
TEST_F(TestPlacer, HidePrivateHidesPrivateRowsAndShortensTheUnit) {
  add("m", "module", "");
  const int u = unit("m::U", "m");
  const int a = row("m::U#a", "m::U");
  const int b = row("m::U#b", "m::U", 100, 50, "-");
  const int c = row("m::U#c", "m::U");
  const PlacedScene p = place({{"*", "hide-private", "yes"}});
  EXPECT_FALSE(p.shown[b]);
  EXPECT_TRUE(p.shown[a]);
  EXPECT_DOUBLE_EQ(p.boxes[u].h, 22 + 2 * 11 + 6);
  EXPECT_DOUBLE_EQ(p.boxes[c].y, p.boxes[a].y + 11);
}

// @verifies VER-01727-1
TEST_F(TestPlacer, AUnitLaidAsAListIsAsWideAsItsLongestName) {
  add("m", "module", "");
  const int u = unit("m::U", "m", 100);
  row("m::U#a", "m::U", 300, 200);
  row("m::U#b", "m::U", 280, 120);
  EXPECT_DOUBLE_EQ(place().boxes[u].w, 300);
  EXPECT_DOUBLE_EQ(place({{"id m::U", "layout", "list"}}).boxes[u].w, 200);
}

// @verifies VER-01727-1
TEST_F(TestPlacer, AUnitLaidAsATableHasAHeaderRow) {
  add("m", "module", "");
  const int u = unit("m::U", "m");
  const int a = row("m::U#a", "m::U");
  const PlacedScene p = place({{"id m::U", "layout", "table"}});
  EXPECT_DOUBLE_EQ(p.boxes[a].y, p.boxes[u].y + 22 + 11);
  EXPECT_DOUBLE_EQ(p.boxes[u].h, 22 + 2 * 11 + 6);
}

// @verifies VER-01727-1
TEST_F(TestPlacer, ACollapsedUnitIsItsHeadAlone) {
  add("m", "module", "");
  const int u = unit("m::U", "m");
  const int a = row("m::U#a", "m::U");
  const PlacedScene p = place({{"id m::U", "layout", "collapsed"}});
  EXPECT_FALSE(p.shown[a]);
  EXPECT_DOUBLE_EQ(p.boxes[u].h, 22 + 6);
}

// @verifies VER-01727-1
TEST_F(TestPlacer, ACollapsedContainerShowsNothingInside) {
  const int m = add("m", "module", "", {500});
  const int u = unit("m::U", "m");
  const int a = row("m::U#a", "m::U");
  const PlacedScene p = place({{"id m", "layout", "collapsed"}});
  EXPECT_TRUE(p.shown[m]);
  EXPECT_FALSE(p.shown[u]);
  EXPECT_FALSE(p.shown[a]);
  EXPECT_DOUBLE_EQ(p.boxes[m].w, 500);
  EXPECT_DOUBLE_EQ(p.boxes[m].h, profile.module.top + profile.module.bottom);
}

// @verifies VER-01727-1
TEST_F(TestPlacer, AContainerLaidAsAListStacksItsUnitsAsHeads) {
  add("m", "module", "");
  const int a = unit("m::A", "m");
  row("m::A#x", "m::A");
  const int b = unit("m::B", "m");
  const int c = unit("m::C", "m");
  const PlacedScene p = place({{"id m", "layout", "list"}});
  EXPECT_DOUBLE_EQ(p.boxes[a].h, 22 + 6);
  EXPECT_DOUBLE_EQ(p.boxes[a].x, p.boxes[b].x);
  EXPECT_DOUBLE_EQ(p.boxes[b].x, p.boxes[c].x);
  EXPECT_DOUBLE_EQ(p.boxes[b].y, p.boxes[a].y + p.boxes[a].h + profile.module.gap);
  EXPECT_DOUBLE_EQ(p.boxes[c].y, p.boxes[b].y + p.boxes[b].h + profile.module.gap);
}

// @verifies VER-01727-1
TEST_F(TestPlacer, TheSelectorsPickWhatTheySayAndALaterRuleWins) {
  add("m", "module", "");
  unit("m::U", "m");
  const int inM = row("m::U#p", "m::U", 100, 50, "-");
  add("n", "module", "");
  unit("n::V", "n");
  const int inN = row("n::V#p", "n::V", 100, 50, "-");
  const PlacedScene in = place({{"in m", "hide-private", "yes"}});
  EXPECT_FALSE(in.shown[inM]);
  EXPECT_TRUE(in.shown[inN]);
  const PlacedScene id = place({{"id n::V#p", "hide-private", "yes"}});
  EXPECT_TRUE(id.shown[inM]);
  EXPECT_FALSE(id.shown[inN]);
  const PlacedScene later = place({{"*", "hide-private", "yes"}, {"in n", "hide-private", "no"}});
  EXPECT_FALSE(later.shown[inM]);
  EXPECT_TRUE(later.shown[inN]);
}

TEST_F(TestPlacer, APackagesBoxesComeAfterTheBoxesTheyInheritFrom) {
  profile.package.atLeast = 5000;  // one shelf: the order shows left to right
  add("p", "package", "");
  const int heirs = add("p::h", "module", "p");
  unit("p::h::Heir", "p::h");
  const int bases = add("p::b", "module", "p");
  unit("p::b::Base", "p::b");
  doc.links.push_back({"p::h::Heir", "p::b::Base", "inherits", 1, "", {}});
  const PlacedScene p = place();
  EXPECT_LT(p.boxes[bases].x, p.boxes[heirs].x);  // the bases' module first, though the tool gave it second
  profile.inheritOrder = false;
  const PlacedScene asGiven = place();
  EXPECT_LT(asGiven.boxes[heirs].x, asGiven.boxes[bases].x);
}

TEST_F(TestPlacer, AModulesInterfacesComeFirstUnlessTheProfileSaysLast) {
  profile.module.atLeast = 5000;
  add("m", "module", "");
  const int u = unit("m::U", "m");
  const int i = add("m::I", "interface", "m", {100});
  EXPECT_LT(place().boxes[i].x, place().boxes[u].x);
  profile.ifacesFirst = false;
  EXPECT_LT(place().boxes[u].x, place().boxes[i].x);
}

TEST_F(TestPlacer, ACycleOfInheritanceOrParentsStillPlacesEveryBox) {
  add("m", "module", "");
  const int a = unit("m::A", "m");
  const int b = unit("m::B", "m");
  doc.links.push_back({"m::A", "m::B", "inherits", 1, "", {}});
  doc.links.push_back({"m::B", "m::A", "inherits", 1, "", {}});
  const int x = add("x", "module", "y");
  const int y = add("y", "module", "x");
  const PlacedScene p = place({{"in x", "hide-private", "yes"}});
  for (int i : {a, b, x, y}) EXPECT_TRUE(p.shown[i]) << doc.nodes[i].id;
}

TEST_F(TestPlacer, ANodeWhoseParentIsMissingSitsAtTheTopAndARowThereIsNotDrawn) {
  const int u = unit("gone::U", "gone");
  const int r = row("gone::U2#x", "gone::U2");
  const int note = add("m::U#note", "note", "m::U");
  add("m", "module", "");
  const int owner = unit("m::U", "m");
  const PlacedScene p = place();
  EXPECT_TRUE(p.shown[u]);
  EXPECT_FALSE(p.shown[r]);
  EXPECT_FALSE(p.shown[note]);  // a unit's child that is no row is not drawn as one
  EXPECT_DOUBLE_EQ(p.boxes[owner].h, 22 + 6);
}

/// The looks of `sources` over the test's scene, its roles the node kinds'.
drift::core::scene::Looks looksOf(const SceneDocument& doc, const std::vector<drift::core::scene::StyleSource>& sources) {
  const drift::core::scene::StyleSheet sheet(sources);
  return drift::core::scene::Cascade(doc, sheet, {}).resolve();
}

/// The placer places by the hidden and the layout the resolved looks give, whichever layer's rule set them: a design
/// that folds a module, lays a unit out as a table and hides a unit is placed so, and a layout a box cannot take is
/// left (REQ-01744-1, DS-1336).
// @verifies VER-01744-1
TEST_F(TestPlacer, HiddenAndLayoutComeFromTheResolvedLooks) {
  using drift::core::scene::StyleLayer;
  const int m = add("m", "module", "", {500});
  const int u = unit("m::U", "m");
  row("m::U#a", "m::U");
  const int n = add("n", "module", "");
  const int v = unit("n::V", "n");
  const int va = row("n::V#a", "n::V");
  const int w = unit("n::W", "n");
  const int priv = row("n::W#p", "n::W", 100, 50, "-");
  const Placer placer(doc, profile);
  const auto looks = looksOf(doc, {{StyleLayer::Design, "style.ds", 1,
                                    "id m: layout collapsed\nid n::V: layout table\nid n::W: hidden\nid n: layout rows"}});
  const PlacedScene p = placer.placeAs(placer.sizes(looks));
  const PlacedScene same = place({{"id m", "layout", "collapsed"}, {"id n::V", "layout", "table"}});
  EXPECT_TRUE(p.shown[m]);
  EXPECT_FALSE(p.shown[u]);
  EXPECT_DOUBLE_EQ(p.boxes[m].h, same.boxes[m].h);
  EXPECT_DOUBLE_EQ(p.boxes[va].y, p.boxes[v].y + 22 + 11);  // the table's header row
  EXPECT_FALSE(p.shown[w]);
  EXPECT_FALSE(p.shown[priv]);  // inside a hidden unit
  EXPECT_EQ(placer.sizes(looks).boxLayout[n], "grid");  // rows is no layout of a module
  EXPECT_TRUE(placer.sizes(looksOf(doc, {}), true).hidden[priv]);  // private rows hidden as asked, as hide-private did
}

/// The reader's layer is the last: its rule wins over the design's on the same box, as a reader folding or unfolding
/// a box the design laid out (REQ-01744-1, DS-1336).
// @verifies VER-01744-1
TEST_F(TestPlacer, AReadersRuleWinsOverTheDesigns) {
  using drift::core::scene::StyleLayer;
  add("m", "module", "");
  const int u = unit("m::U", "m");
  const int a = row("m::U#a", "m::U");
  const Placer placer(doc, profile);
  const auto designOnly = looksOf(doc, {{StyleLayer::Design, "style.ds", 1, "id m::U: layout collapsed"}});
  EXPECT_FALSE(placer.placeAs(placer.sizes(designOnly)).shown[a]);
  const auto read = looksOf(doc, {{StyleLayer::Reader, "", 1, "id m::U: layout rows"},
                                  {StyleLayer::Design, "style.ds", 1, "id m::U: layout collapsed"}});
  const PlacedScene p = placer.placeAs(placer.sizes(read));
  EXPECT_TRUE(p.shown[a]);
  EXPECT_DOUBLE_EQ(p.boxes[u].h, 22 + 11 + 6);
}

/// Two modules of four units each, a unit with a private row: the scene the isolation tests cut from.
class TestPlacerIsolating : public TestPlacer {
 protected:
  void build() {
    for (const std::string m : {"a", "b"}) {
      add(m, "module", "", {60});
      for (const std::string u : {"U1", "U2", "U3", "U4"}) {
        unit(m + "::" + u, m, 160);
        row(m + "::" + u + "#x", m + "::" + u, 200);
        row(m + "::" + u + "#y", m + "::" + u, 120, 40, "-");
      }
    }
  }
  int at(const std::string& id) const {
    for (std::size_t i = 0; i < doc.nodes.size(); ++i)
      if (doc.nodes[i].id == id) return static_cast<int>(i);
    return -1;
  }
  PlacedScene isolate(const std::set<std::string>& ids, const std::vector<SizeRule>& rules = {}) const {
    return Placer(doc, profile).place(rules, nullptr, &ids);
  }
};

/// Isolating places only the isolated boxes, with what is inside them, together at the top: the modules around them
/// and every other box are not shown, and the world holds only what is left (REQ-01732-1, DS-1349).
// @verifies VER-01732-1
TEST_F(TestPlacerIsolating, OnlyTheIsolatedBoxesArePlacedTogetherAtTheTop) {
  profile.root.atLeast = 1000;  // room for both on one shelf
  build();
  const PlacedScene all = place();
  const PlacedScene p = isolate({"a::U3", "b::U2"});
  for (std::size_t i = 0; i < doc.nodes.size(); ++i) {
    const std::string& id = doc.nodes[i].id;
    const bool kept = id.rfind("a::U3", 0) == 0 || id.rfind("b::U2", 0) == 0;
    EXPECT_EQ(p.shown[i], kept) << id;
  }
  const Box& u3 = p.boxes[at("a::U3")];
  const Box& u2 = p.boxes[at("b::U2")];
  EXPECT_DOUBLE_EQ(u3.y, u2.y);  // one shelf, side by side
  EXPECT_DOUBLE_EQ(u2.x, u3.x + u3.w + profile.root.gap);
  EXPECT_DOUBLE_EQ(p.world.w, u3.w + profile.root.gap + u2.w);
  EXPECT_DOUBLE_EQ(p.world.h, std::max(u3.h, u2.h));
  EXPECT_LT(p.world.w * p.world.h, all.world.w * all.world.h / 4);
  EXPECT_TRUE(inside(p.boxes[at("a::U3#x")], u3));
}

/// A box keeps its size when isolated: what is inside it is placed as it was, only where it lands moves
/// (REQ-01732-1, DS-1349).
// @verifies VER-01732-1
TEST_F(TestPlacerIsolating, AnIsolatedBoxKeepsItsSize) {
  build();
  const PlacedScene all = place();
  const PlacedScene p = isolate({"a"});
  const Box& before = all.boxes[at("a")];
  const Box& after = p.boxes[at("a")];
  EXPECT_DOUBLE_EQ(after.w, before.w);
  EXPECT_DOUBLE_EQ(after.h, before.h);
  EXPECT_FALSE(p.shown[at("b")]);
  for (const std::string u : {"a::U1", "a::U4#y"}) {
    EXPECT_DOUBLE_EQ(p.boxes[at(u)].x - after.x, all.boxes[at(u)].x - before.x) << u;
    EXPECT_DOUBLE_EQ(p.boxes[at(u)].y - after.y, all.boxes[at(u)].y - before.y) << u;
  }
}

/// Isolating a row isolates its unit; an identity no node has is ignored, and when none is known every box is placed
/// as without isolating; the size rules still apply to what is left (REQ-01732-1, DS-1349).
// @verifies VER-01732-1
TEST_F(TestPlacerIsolating, ARowStandsForItsUnitAndAnUnknownIdentityIsIgnored) {
  build();
  const PlacedScene row = isolate({"b::U4#x", "nowhere"});
  EXPECT_TRUE(row.shown[at("b::U4")]);
  EXPECT_TRUE(row.shown[at("b::U4#y")]);
  EXPECT_FALSE(row.shown[at("b::U3")]);
  const PlacedScene none = isolate({"nowhere"});
  const PlacedScene all = place();
  for (std::size_t i = 0; i < doc.nodes.size(); ++i) {
    EXPECT_EQ(none.shown[i], all.shown[i]) << doc.nodes[i].id;
    EXPECT_DOUBLE_EQ(none.boxes[i].x, all.boxes[i].x) << doc.nodes[i].id;
  }
  const PlacedScene lean = isolate({"a::U1"}, {{"*", "hide-private", "yes"}});
  EXPECT_FALSE(lean.shown[at("a::U1#y")]);
  EXPECT_DOUBLE_EQ(lean.boxes[at("a::U1")].h, 22 + 11 + 6);
}

/// Isolating follows an earlier placement as placing does: the top's shelves come out no wider than it kept them
/// (REQ-01732-1, DS-1349).
// @verifies VER-01732-1
TEST_F(TestPlacerIsolating, IsolatingFollowsAnEarlierPlacement) {
  build();
  const PlacedScene all = place();
  const std::set<std::string> ids{"a::U1", "a::U2", "a::U3", "a::U4", "b::U1", "b::U2", "b::U3", "b::U4"};
  const PlacedScene p = Placer(doc, profile).place({}, &all.widths, &ids);
  EXPECT_LE(p.world.w, all.world.w);
  EXPECT_TRUE(p.shown[at("b::U4")]);
  EXPECT_FALSE(p.shown[at("a")]);
}

}  // namespace
