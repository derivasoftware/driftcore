#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/kind/KindTable.hpp"

namespace {

using drift::core::kind::Base;
using drift::core::kind::BaseRelation;
using drift::core::kind::KindTable;

/// The core's bases sit at the places Base names, interned first,, under one root, in the tree doc/SHAPE-base-kinds.md draws.
TEST(TestKindTable, TheBasesSitAtTheirPlacesInTheirTree) {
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
  const auto cls = t.add("design::class", "classifier");
  const auto iface = t.add("design::interface", "classifier");
  const auto method = t.add("design::method", "operation");
  const auto req = t.add("design::requirement", "artefact", {"level"});
  const auto sreq = t.add("design::system-requirement", req);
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
  const auto req = t.add("design::requirement", "artefact", {"level"});
  const auto diagram = t.add("design::diagram", "view", {"kind"});
  EXPECT_TRUE(t.declares(req, "status"));
  EXPECT_TRUE(t.declares(req, "level"));
  EXPECT_TRUE(t.declares(diagram, "include"));
  EXPECT_FALSE(t.declares(diagram, "status"));
}

/// A name is declared once, a base's included, and a parent must be in the table.
TEST(TestKindTable, ANameIsDeclaredOnceUnderAParentTheTableHolds) {
  KindTable t = KindTable::entities();
  t.add("design::class", "classifier");
  EXPECT_THROW(t.add("design::class", "classifier"), std::invalid_argument);
  EXPECT_THROW(t.add("classifier", "structure"), std::invalid_argument);
  EXPECT_THROW(t.add("design::widget", "gadget"), std::invalid_argument);
  EXPECT_FALSE(t.idOf("design::widget").has_value());
}

/// A kind is interned by its qualified name at the next place, in the order loaded (METADOMAIN-2 §1): two domains
/// loaded in either order hold their kinds apart by name, and each name finds its kind whatever its place.
TEST(TestKindTable, KindsAreInternedByQualifiedNameInLoadOrder) {
  for (const bool designFirst : {true, false}) {
    KindTable t = KindTable::entities();
    const auto design = [&] { t.add("design::class", "classifier"); t.add("design::requirement", "artefact"); };
    const auto flow = [&] { t.add("flow::stage", "container"); t.add("flow::activity", "operation"); };
    if (designFirst) { design(); flow(); } else { flow(); design(); }
    EXPECT_EQ(*t.idOf(designFirst ? "design::class" : "flow::stage"), t.size() - 4);
    EXPECT_EQ(t.nameOf(*t.idOf("flow::activity")), "flow::activity");
    EXPECT_TRUE(t.isA(*t.idOf("flow::activity"), Base::Feature));
    EXPECT_TRUE(t.isA(*t.idOf("design::requirement"), Base::Artefact));
  }
}

/// A place the table does not hold is refused where a kind is read, and is no kind of anything.
TEST(TestKindTable, APlaceTheTableDoesNotHoldIsRefused) {
  KindTable t = KindTable::entities();
  EXPECT_FALSE(t.holds(12));
  EXPECT_THROW(t.nameOf(12), std::out_of_range);
  EXPECT_THROW(t.add("design::class", 12), std::invalid_argument);
  EXPECT_FALSE(t.isA(12, Base::Entity));
}

/// Descent holds past 64 kinds: the ancestors' bits grow with the table.
TEST(TestKindTable, DescentHoldsPastSixtyFourKinds) {
  KindTable t = KindTable::entities();
  drift::core::kind::KindId parent = static_cast<drift::core::kind::KindId>(Base::Classifier);
  std::vector<drift::core::kind::KindId> chain;
  for (int i = 0; i < 200; ++i) chain.push_back(parent = t.add("deep::k" + std::to_string(i), parent));  // a chain 200 deep
  EXPECT_EQ(t.size(), 212u);
  EXPECT_TRUE(t.isA(chain[199], Base::Classifier));
  EXPECT_TRUE(t.isA(chain[199], chain[70]));
  EXPECT_FALSE(t.isA(chain[70], chain[199]));
  EXPECT_FALSE(t.isA(chain[199], Base::Artefact));
  EXPECT_EQ(t.descendantsOf(chain[150]).size(), 50u);
}

}  // namespace
