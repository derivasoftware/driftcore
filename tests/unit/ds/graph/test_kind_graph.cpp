#include <gtest/gtest.h>

#include "ds/graph/Graph.hpp"

namespace {

using ds::kind::Base;
using ds::kind::BaseRelation;
using ds::kind::KindId;
using ds::kind::KindTable;

struct Shop {
  KindTable kinds = KindTable::entities();
  KindTable relationKinds = KindTable::relations();
  KindId cls = kinds.add(ds::kind::kindId(1, 0), "class", "classifier");
  KindId iface = kinds.add(ds::kind::kindId(1, 1), "interface", "classifier");
  KindId req = kinds.add(ds::kind::kindId(1, 2), "requirement", "artefact");
  KindId uses = relationKinds.add(ds::kind::kindId(1, 3), "uses", "depends");
  KindId owns = relationKinds.add(ds::kind::kindId(1, 4), "owns", "depends");
  KindId verifies = relationKinds.add(ds::kind::kindId(1, 5), "verifies", "traces");
};

/// What is asked of a base is answered for every kind below it, whatever domain declared it.
TEST(TestGraph, ABaseIsAnsweredForEveryKindBelowIt) {
  Shop s;
  ds::graph::Graph g(s.kinds, s.relationKinds);
  g.declare({s.cls, "shop::Cart", "Cart", "shop"});
  g.declare({s.iface, "shop::IStore", "IStore", "shop"});
  g.declare({s.req, "REQ-1", "REQ-1", ""});
  g.declare({s.cls, "shop::Ghost", "Ghost", "shop", {}, {}, {}, true});  // named, never declared
  g.relate({s.uses, "shop::Cart", "shop::IStore"});
  g.relate({s.owns, "shop::Cart", "shop::Line"});
  g.relate({s.verifies, "VER-1", "REQ-1"});
  const auto classifiers = g.entitiesOf(static_cast<KindId>(Base::Classifier));
  ASSERT_EQ(classifiers.size(), 2u);
  EXPECT_EQ(classifiers[0]->id, "shop::Cart");
  EXPECT_EQ(g.entitiesOf(static_cast<KindId>(Base::Artefact)).size(), 1u);
  EXPECT_EQ(g.relationsOf(static_cast<KindId>(BaseRelation::Depends)).size(), 2u);
  EXPECT_EQ(g.relationsOf(s.uses).size(), 1u);
  EXPECT_EQ(g.from("shop::Cart").size(), 2u);
  EXPECT_EQ(g.to("REQ-1").size(), 1u);
}

/// An entity meets the one kept under its identity; one only named is declared at last where it is written.
TEST(TestGraph, AnEntityMeetsTheOneKeptUnderItsIdentity) {
  Shop s;
  ds::graph::Graph g(s.kinds, s.relationKinds);
  g.declare({s.cls, "shop::Cart", "Cart", "shop", {}, {}, {}, true});
  const auto& kept = g.declare({s.cls, "shop::Cart", "Cart", "shop", {{"doc", "a cart"}}});
  EXPECT_FALSE(kept.expected);
  EXPECT_EQ(g.find("shop::Cart")->field("doc"), "a cart");
  EXPECT_EQ(g.find("shop::Cart")->field("nothing"), "");
  EXPECT_EQ(g.find("nowhere"), nullptr);
}

}  // namespace
