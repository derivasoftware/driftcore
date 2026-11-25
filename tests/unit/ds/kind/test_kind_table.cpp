#include <gtest/gtest.h>

#include <stdexcept>

#include "ds/kind/KindTable.hpp"

namespace {

using ds::kind::Base;
using ds::kind::BaseRelation;
using ds::kind::KindTable;

/// The core's bases sit at the ids Base names, under one root, in the tree BASE-KINDS.md draws.
TEST(TestKindTable, TheBasesSitAtTheirIdsInTheirTree) {
  const KindTable t = KindTable::entities();
  EXPECT_EQ(t.nameOf(static_cast<ds::kind::KindId>(Base::Classifier)), "classifier");
  EXPECT_EQ(t.nameOf(static_cast<ds::kind::KindId>(Base::View)), "view");
  EXPECT_EQ(*t.idOf("operation"), static_cast<ds::kind::KindId>(Base::Operation));
  EXPECT_FALSE(t.parentOf(static_cast<ds::kind::KindId>(Base::Entity)).has_value());
  EXPECT_TRUE(t.isA(static_cast<ds::kind::KindId>(Base::Operation), Base::Feature));
  EXPECT_TRUE(t.isA(static_cast<ds::kind::KindId>(Base::Operation), Base::Structure));
  EXPECT_FALSE(t.isA(static_cast<ds::kind::KindId>(Base::Operation), Base::Behaviour));
  const KindTable r = KindTable::relations();
  EXPECT_EQ(*r.idOf("traces"), static_cast<ds::kind::KindId>(BaseRelation::Traces));
}

/// A domain's kind is a child of a base, and of one another: a mechanism that asks for a base finds it.
TEST(TestKindTable, ADomainsKindsAreChildrenOfTheBases) {
  KindTable t = KindTable::entities();
  const auto cls = t.add("class", "classifier");
  const auto iface = t.add("interface", "classifier");
  const auto method = t.add("method", "operation");
  const auto req = t.add("requirement", "artefact", {"level"});
  const auto sreq = t.add("system-requirement", req);
  EXPECT_TRUE(t.isA(cls, Base::Classifier));
  EXPECT_TRUE(t.isA(iface, Base::Structure));
  EXPECT_TRUE(t.isA(method, Base::Feature));
  EXPECT_TRUE(t.isA(sreq, req));
  EXPECT_TRUE(t.isA(sreq, Base::Artefact));
  EXPECT_FALSE(t.isA(cls, iface));
  EXPECT_EQ(t.lineOf(sreq), (std::vector<ds::kind::KindId>{sreq, req, static_cast<ds::kind::KindId>(Base::Artefact),
                                                             static_cast<ds::kind::KindId>(Base::Entity)}));
  const auto classifiers = t.descendantsOf(static_cast<ds::kind::KindId>(Base::Classifier));
  EXPECT_EQ(classifiers, (std::vector<ds::kind::KindId>{static_cast<ds::kind::KindId>(Base::Classifier), cls, iface}));
}

/// A kind declares its own fields and its ancestors': every artefact has a status, every view an include.
TEST(TestKindTable, AKindDeclaresItsAncestorsFields) {
  KindTable t = KindTable::entities();
  const auto req = t.add("requirement", "artefact", {"level"});
  const auto diagram = t.add("diagram", "view", {"kind"});
  EXPECT_TRUE(t.declares(req, "status"));
  EXPECT_TRUE(t.declares(req, "level"));
  EXPECT_TRUE(t.declares(diagram, "include"));
  EXPECT_FALSE(t.declares(diagram, "status"));
}

/// A name is declared once, a base's included, and a parent must be in the table.
TEST(TestKindTable, ANameIsDeclaredOnceUnderAParentTheTableHolds) {
  KindTable t = KindTable::entities();
  t.add("class", "classifier");
  EXPECT_THROW(t.add("class", "classifier"), std::invalid_argument);
  EXPECT_THROW(t.add("classifier", "structure"), std::invalid_argument);
  EXPECT_THROW(t.add("widget", "gadget"), std::invalid_argument);
  EXPECT_FALSE(t.idOf("widget").has_value());
}

}  // namespace
