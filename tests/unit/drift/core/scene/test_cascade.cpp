#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/scene/Cascade.hpp"

namespace {

using drift::core::scene::Cascade;
using drift::core::scene::Looks;
using drift::core::scene::Node;
using drift::core::scene::SceneDocument;
using drift::core::scene::StyleLayer;
using drift::core::scene::StyleSheet;

/// A node of the tests' own.
Node node(const std::string& id, const std::string& kind, const std::string& parent) {
  Node n;
  n.id = id;
  n.kind = kind;
  n.parent = parent;
  return n;
}

/// The value one property of a node resolves to; "" when unset.
std::string valueOf(const Looks& looks, int i, const std::string& property) {
  for (const auto& v : looks.sets[looks.nodes[i]])
    if (v.property == property) return v.value;
  return "";
}

/// A node with no role of its own takes its kind's, and a relation its kind's (DS-1336).
TEST(TestCascade, ANodeWithoutARoleTakesItsNodeKinds) {
  EXPECT_EQ(Cascade::roleOfKind("package"), "container");
  EXPECT_EQ(Cascade::roleOfKind("interface"), "contract");
  EXPECT_EQ(Cascade::roleOfKind("row"), "member");
  EXPECT_EQ(Cascade::roleOfKind("unit"), "type");
  EXPECT_EQ(Cascade::roleOfLink("inherits"), "hierarchy");
  EXPECT_EQ(Cascade::roleOfLink("realises"), "contract");
  EXPECT_EQ(Cascade::roleOfLink("calls"), "use");
  EXPECT_EQ(Cascade::roleOfLink("draws"), "");
  SceneDocument doc;
  doc.nodes = {node("p", "package", ""), node("p::I", "interface", "p")};
  const StyleSheet sheet({{StyleLayer::Design, "", 1, "role container: bold\nrole contract: italic"}});
  const Looks looks = Cascade(doc, sheet, {"", ""}).resolve();
  EXPECT_EQ(valueOf(looks, 0, "bold"), "yes");
  EXPECT_EQ(valueOf(looks, 1, "italic"), "yes");
  EXPECT_EQ(valueOf(looks, 1, "bold"), "");
}

/// A tag rule holds for any value of the tag, or only the one written.
TEST(TestCascade, ATagRuleHoldsForAnyValueOrTheOneGiven) {
  SceneDocument doc;
  doc.nodes = {node("A", "unit", ""), node("B", "unit", "")};
  doc.nodes[0].tags = {{"layer", "core"}, {"abstract", ""}};
  doc.nodes[1].tags = {{"layer", "tool"}};
  const StyleSheet sheet({{StyleLayer::Design, "", 1, "tag layer: dim\ntag layer=core: bold\ntag abstract: italic"}});
  const Looks looks = Cascade(doc, sheet, {"", ""}).resolve();
  EXPECT_EQ(valueOf(looks, 0, "dim"), "yes");
  EXPECT_EQ(valueOf(looks, 1, "dim"), "yes");
  EXPECT_EQ(valueOf(looks, 0, "bold"), "yes");
  EXPECT_EQ(valueOf(looks, 1, "bold"), "");
  EXPECT_EQ(valueOf(looks, 0, "italic"), "yes");
  EXPECT_EQ(valueOf(looks, 1, "italic"), "");
}

}  // namespace
