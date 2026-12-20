#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/scene/Placer.hpp"

namespace {

using drift::core::scene::Node;
using drift::core::scene::PlacementProfile;
using drift::core::scene::Placer;
using drift::core::scene::ResolvedSizes;
using drift::core::scene::SceneDocument;

/// A package holding a module of a unit with a private row, and a unit beside the module (DS-1334).
SceneDocument scene() {
  SceneDocument doc;
  const auto add = [&](const std::string& id, const std::string& kind, const std::string& parent, const std::string& vis = "+") {
    Node n;
    n.id = id;
    n.kind = kind;
    n.parent = parent;
    n.visibility = vis;
    doc.nodes.push_back(n);
  };
  add("p", "package", "");           // 0
  add("p::m", "module", "p");        // 1
  add("p::m::U", "unit", "p::m");    // 2
  add("p::m::U#a", "row", "p::m::U", "-");  // 3
  add("p::V", "unit", "p");          // 4
  add("p::V#b", "row", "p::V");      // 5
  return doc;
}

TEST(TestPlacer, NoRuleHidesNothingAndLaysOutAsRowsAndGrid) {
  const SceneDocument doc = scene();
  const ResolvedSizes r = Placer(doc, PlacementProfile{}).resolve({});
  EXPECT_EQ(r.hidden, std::vector<bool>(6, false));
  EXPECT_EQ(r.unitLayout[2], "rows");
  EXPECT_EQ(r.boxLayout[1], "grid");
}

TEST(TestPlacer, ACollapsedContainerHidesEverythingInsideIt) {
  const SceneDocument doc = scene();
  const ResolvedSizes r = Placer(doc, PlacementProfile{}).resolve({{"id p::m", "layout", "collapsed"}});
  EXPECT_FALSE(r.hidden[1]);
  EXPECT_TRUE(r.hidden[2]);
  EXPECT_TRUE(r.hidden[3]);
  EXPECT_FALSE(r.hidden[4]);
}

TEST(TestPlacer, AContainerLaidOutAsAListLaysItsOwnUnitsAsHeads) {
  const SceneDocument doc = scene();
  const ResolvedSizes r = Placer(doc, PlacementProfile{}).resolve({{"id p", "layout", "list"}});
  EXPECT_EQ(r.unitLayout[4], "bar");
  EXPECT_TRUE(r.hidden[5]);
  EXPECT_EQ(r.unitLayout[2], "rows");  // inside a module of its own, not the list's
  EXPECT_FALSE(r.hidden[3]);
}

TEST(TestPlacer, HidePrivateHidesOnlyPrivateRows) {
  const SceneDocument doc = scene();
  const ResolvedSizes r = Placer(doc, PlacementProfile{}).resolve({{"*", "hide-private", "yes"}});
  EXPECT_TRUE(r.hidden[3]);
  EXPECT_FALSE(r.hidden[5]);
  EXPECT_FALSE(r.hidden[2]);
}

}  // namespace
