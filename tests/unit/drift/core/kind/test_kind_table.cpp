#include <gtest/gtest.h>

#include <stdexcept>

#include "drift/core/kind/KindTable.hpp"

namespace {

using drift::core::kind::Base;
using drift::core::kind::BaseRelation;
using drift::core::kind::KindTable;

/// The core's bases sit at the ids Base names, under one root, in the tree doc/SHAPE-base-kinds.md draws.
TEST(TestKindTable, TheBasesSitAtTheirIdsInTheirTree) {
  const KindTable t = KindTable::entities();
  EXPECT_EQ(t.nameOf(static_cast<drift::core::kind::KindId>(Base::Classifier)), "classifier");
  EXPECT_EQ(t.nameOf(static_cast<drift::core::kind::KindId>(Base::View)), "view");
  EXPECT_EQ(*t.idOf("operation"), static_cast<drift::core::kind::KindId>(Base::Operation));
  EXPECT_FALSE(t.parentOf(static_cast<drift::core::kind::KindId>(Base::Entity)).has_value());
  EXPECT_TRUE(t.isA(static_cast<drift::core::kind::KindId>(Base::Operation), Base::Feature));
  EXPECT_TRUE(t.isA(static_cast<drift::core::kind::KindId>(Base::Operation), Base::Structure));
  EXPECT_FALSE(t.isA(static_cast<drift::core::kind::KindId>(Base::Operation), Base::Behaviour));
  const KindTable r = KindTable::relations();
  EXPECT_EQ(*r.idOf("traces"), static_cast<drift::core::kind::KindId>(BaseRelation::Traces));
}

/// A domain's kind is a child of a base, and of one another: a mechanism that asks for a base finds it.
TEST(TestKindTable, ADomainsKindsAreChildrenOfTheBases) {
  KindTable t = KindTable::entities();
  const auto cls = t.add(drift::core::kind::kindId(1, 0), "class", "classifier");
  const auto iface = t.add(drift::core::kind::kindId(1, 1), "interface", "classifier");
  const auto method = t.add(drift::core::kind::kindId(1, 2), "method", "operation");
  const auto req = t.add(drift::core::kind::kindId(1, 3), "requirement", "artefact", {"level"});
  const auto sreq = t.add(drift::core::kind::kindId(1, 4), "system-requirement", req);
  EXPECT_TRUE(t.isA(cls, Base::Classifier));
  EXPECT_TRUE(t.isA(iface, Base::Structure));
  EXPECT_TRUE(t.isA(method, Base::Feature));
  EXPECT_TRUE(t.isA(sreq, req));
  EXPECT_TRUE(t.isA(sreq, Base::Artefact));
  EXPECT_FALSE(t.isA(cls, iface));
  EXPECT_EQ(t.lineOf(sreq), (std::vector<drift::core::kind::KindId>{sreq, req, static_cast<drift::core::kind::KindId>(Base::Artefact),
                                                             static_cast<drift::core::kind::KindId>(Base::Entity)}));
  const auto classifiers = t.descendantsOf(static_cast<drift::core::kind::KindId>(Base::Classifier));
  EXPECT_EQ(classifiers, (std::vector<drift::core::kind::KindId>{static_cast<drift::core::kind::KindId>(Base::Classifier), cls, iface}));
}

/// A kind declares its own fields and its ancestors': every artefact has a status, every view an include.
TEST(TestKindTable, AKindDeclaresItsAncestorsFields) {
  KindTable t = KindTable::entities();
  const auto req = t.add(drift::core::kind::kindId(1, 5), "requirement", "artefact", {"level"});
  const auto diagram = t.add(drift::core::kind::kindId(1, 6), "diagram", "view", {"kind"});
  EXPECT_TRUE(t.declares(req, "status"));
  EXPECT_TRUE(t.declares(req, "level"));
  EXPECT_TRUE(t.declares(diagram, "include"));
  EXPECT_FALSE(t.declares(diagram, "status"));
}

/// A name is declared once, a base's included, and a parent must be in the table.
TEST(TestKindTable, ANameIsDeclaredOnceUnderAParentTheTableHolds) {
  KindTable t = KindTable::entities();
  t.add(drift::core::kind::kindId(1, 7), "class", "classifier");
  EXPECT_THROW(t.add(drift::core::kind::kindId(1, 8), "class", "classifier"), std::invalid_argument);
  EXPECT_THROW(t.add(drift::core::kind::kindId(1, 9), "classifier", "structure"), std::invalid_argument);
  EXPECT_THROW(t.add(drift::core::kind::kindId(1, 10), "widget", "gadget"), std::invalid_argument);
  EXPECT_FALSE(t.idOf("widget").has_value());
}

/// Ids are stable per domain: two domains extending the core apart never collide, in whichever order they are loaded.
TEST(TestKindTable, TwoDomainsExtendTheCoreApartInAnyOrder) {
  using drift::core::kind::kindId;
  for (const bool shopFirst : {true, false}) {
    KindTable t = KindTable::entities();
    const auto shop = [&] { t.add(kindId(1, 0), "class", "classifier"); t.add(kindId(1, 1), "requirement", "artefact"); };
    const auto flow = [&] { t.add(kindId(7, 0), "stage", "container"); t.add(kindId(7, 1), "activity", "operation"); };
    if (shopFirst) { shop(); flow(); } else { flow(); shop(); }
    EXPECT_EQ(*t.idOf("class"), kindId(1, 0));
    EXPECT_EQ(*t.idOf("activity"), kindId(7, 1));
    EXPECT_TRUE(t.isA(kindId(7, 1), Base::Feature));
    EXPECT_EQ(drift::core::kind::domainOf(*t.idOf("stage")), 7u);
  }
}

/// An id is declared once, and the core's domain is the core's alone.
TEST(TestKindTable, AnIdIsDeclaredOnceAndTheCoresDomainIsTheCores) {
  using drift::core::kind::kindId;
  KindTable t = KindTable::entities();
  t.add(kindId(1, 0), "class", "classifier");
  EXPECT_THROW(t.add(kindId(1, 0), "struct", "classifier"), std::invalid_argument);
  EXPECT_THROW(t.add(kindId(0, 40), "widget", "classifier"), std::invalid_argument);
}

/// Descent holds past 64 kinds: the ancestors' bits grow with the table.
TEST(TestKindTable, DescentHoldsPastSixtyFourKinds) {
  using drift::core::kind::kindId;
  KindTable t = KindTable::entities();
  drift::core::kind::KindId parent = static_cast<drift::core::kind::KindId>(Base::Classifier);
  for (std::uint16_t i = 0; i < 200; ++i) parent = t.add(kindId(3, i), "k" + std::to_string(i), parent);  // a chain 200 deep
  EXPECT_EQ(t.size(), 212u);
  EXPECT_TRUE(t.isA(kindId(3, 199), Base::Classifier));
  EXPECT_TRUE(t.isA(kindId(3, 199), kindId(3, 70)));
  EXPECT_FALSE(t.isA(kindId(3, 70), kindId(3, 199)));
  EXPECT_FALSE(t.isA(kindId(3, 199), Base::Artefact));
  EXPECT_EQ(t.descendantsOf(kindId(3, 150)).size(), 50u);
}

}  // namespace
