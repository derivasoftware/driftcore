#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/kind/CoreBases.hpp"
#include "drift/core/kind/KindTable.hpp"

namespace {

namespace k = drift::core::kind;
using k::KindId;
using k::KindTable;

KindId place(const KindTable& t, const std::string& name) { return *t.idOf(name); }

/// The core's bases are the table's first places, in the order CoreBases writes them, each a root.
TEST(TestKindTable, TheBasesAreTheFirstPlacesInTheOrderWrittenEachARoot) {
  const KindTable t = KindTable::entities();
  ASSERT_EQ(t.size(), k::entityBases().size());
  for (KindId i = 0; i < t.size(); ++i) {
    EXPECT_EQ(t.nameOf(i), k::entityBases()[i].name);
    EXPECT_FALSE(t.parentOf(i).has_value());
  }
  EXPECT_FALSE(t.isA(place(t, "dynamic"), place(t, "static")));
  EXPECT_TRUE(t.declares(place(t, "view"), "include"));
  const KindTable r = KindTable::relations();
  ASSERT_EQ(r.size(), k::relationBases().size());
  EXPECT_EQ(r.nameOf(place(r, "traces")), "traces");
  EXPECT_FALSE(r.parentOf(place(r, "relation")).has_value());
  EXPECT_TRUE(r.isA(place(r, "traces"), place(r, "relation")));
  EXPECT_FALSE(r.isA(place(r, "traces"), place(r, "shows")));
}

/// A domain's relation with no cross-perspective base sits under the root relation, and only there (DS-1203).
TEST(TestKindTable, ADomainsRelationWithNoCrossPerspectiveBaseSitsUnderTheRootRelation) {
  KindTable r = KindTable::relations();
  const auto root = place(r, "relation");
  const auto calls = r.add("design:calls", "relation");
  const auto refines = r.add("argos:refines", "traces");
  EXPECT_TRUE(r.isA(calls, root));
  EXPECT_FALSE(r.isA(calls, place(r, "traces")));
  EXPECT_TRUE(r.isA(refines, root));
  EXPECT_EQ(r.lineOf(calls), (std::vector<KindId>{calls, root}));
  EXPECT_EQ(r.descendantsOf(root).size(), r.size());
}

/// A domain's kind is a child of a base, and of one another: a mechanism that asks for a base finds it.
TEST(TestKindTable, ADomainsKindsAreChildrenOfTheBases) {
  KindTable t = KindTable::entities();
  const auto cls = t.add("design:class", "static");
  const auto iface = t.add("design:interface", "static");
  const auto seq = t.add("design:sequence", "dynamic");
  const auto req = t.add("design:requirement", "static", {"level"}, {"lifecycle"});
  const auto sreq = t.add("design:system-requirement", req);
  EXPECT_TRUE(t.isA(cls, place(t, "static")));
  EXPECT_TRUE(t.isA(seq, place(t, "dynamic")));
  EXPECT_FALSE(t.isA(seq, place(t, "static")));
  EXPECT_TRUE(t.isA(sreq, req));
  EXPECT_FALSE(t.isA(cls, iface));
  EXPECT_EQ(t.lineOf(sreq), (std::vector<KindId>{sreq, req, place(t, "static")}));
  EXPECT_EQ(t.descendantsOf(place(t, "static")), (std::vector<KindId>{place(t, "static"), cls, iface, req, sreq}));
}

/// A kind declares its own fields, its traits' and its ancestors': a requirement with a lifecycle has a status, a
/// diagram under view an include, and a kind under a requirement both.
TEST(TestKindTable, AKindDeclaresItsTraitsAndAncestorsFields) {
  KindTable t = KindTable::entities();
  const auto req = t.add("design:requirement", "static", {"level"}, {"lifecycle"});
  const auto sreq = t.add("design:system-requirement", req);
  const auto diagram = t.add("design:diagram", "view", {"kind"});
  EXPECT_TRUE(t.declares(req, "status"));
  EXPECT_TRUE(t.declares(req, "level"));
  EXPECT_TRUE(t.declares(sreq, "revision"));
  EXPECT_TRUE(t.declares(diagram, "include"));
  EXPECT_FALSE(t.declares(diagram, "status"));
}

/// A kind carries a trait it declares, and its descendants carry it too; a kind without one does not.
TEST(TestKindTable, AKindHasItsTraitsAndItsAncestors) {
  KindTable t = KindTable::entities();
  const auto req = t.add("design:requirement", "static", {}, {"lifecycle"});
  const auto sreq = t.add("design:system-requirement", req);
  const auto cls = t.add("design:class", "static");
  EXPECT_TRUE(t.has(req, "lifecycle"));
  EXPECT_TRUE(t.has(sreq, "lifecycle"));
  EXPECT_FALSE(t.has(cls, "lifecycle"));
  EXPECT_FALSE(t.has(place(t, "static"), "lifecycle"));
}

/// A name is declared once, a base's included, under a parent the table holds, with traits it knows.
TEST(TestKindTable, ANameIsDeclaredOnceUnderAParentTheTableHoldsWithKnownTraits) {
  KindTable t = KindTable::entities();
  t.add("design:class", "static");
  EXPECT_THROW(t.add("design:class", "static"), std::invalid_argument);
  EXPECT_THROW(t.add("design:widget", "gadget"), std::invalid_argument);
  EXPECT_THROW(t.add("design:widget", "static", {}, {"colour"}), std::invalid_argument);
  EXPECT_FALSE(t.idOf("design:widget").has_value());
}

/// A domain's kind is written domain:kind (METADOMAIN-2 §1): a bare name, a base's name, an empty side, a second colon
/// or a space is refused by name, under a parent by place as by name. Only the table interns the bare bases.
TEST(TestKindTable, AKindNotWrittenDomainColonKindIsRefused) {
  KindTable t = KindTable::entities();
  for (const std::string bad : {"class", "static", ":class", "design:", "a:b:c", "design:my class", ""}) {
    try {
      t.add(bad, "static");
      FAIL() << "accepted " << bad;
    } catch (const std::invalid_argument& e) {
      EXPECT_NE(std::string(e.what()).find("domain:kind"), std::string::npos) << e.what();
    }
    EXPECT_THROW(t.add(bad, place(t, "static")), std::invalid_argument) << bad;
  }
  EXPECT_EQ(t.size(), k::entityBases().size());
  EXPECT_NO_THROW(t.add("argos:system-requirement", "static"));
}

/// A kind is interned by its qualified name at the next place, in the order loaded (METADOMAIN-2 §1): two domains
/// loaded in either order hold their kinds apart by name, and each name finds its kind whatever its place.
TEST(TestKindTable, KindsAreInternedByQualifiedNameInLoadOrder) {
  for (const bool designFirst : {true, false}) {
    KindTable t = KindTable::entities();
    const auto design = [&] { t.add("design:class", "static"); t.add("design:requirement", "static", {}, {"lifecycle"}); };
    const auto flow = [&] { t.add("flow:stage", "static"); t.add("flow:activity", "dynamic"); };
    if (designFirst) { design(); flow(); } else { flow(); design(); }
    EXPECT_EQ(*t.idOf(designFirst ? "design:class" : "flow:stage"), t.size() - 4);
    EXPECT_EQ(t.nameOf(*t.idOf("flow:activity")), "flow:activity");
    EXPECT_TRUE(t.isA(*t.idOf("flow:activity"), place(t, "dynamic")));
    EXPECT_TRUE(t.has(*t.idOf("design:requirement"), "lifecycle"));
  }
}

/// A place the table does not hold is refused where a kind is read, and is no kind of anything.
TEST(TestKindTable, APlaceTheTableDoesNotHoldIsRefused) {
  KindTable t = KindTable::entities();
  const KindId beyond = static_cast<KindId>(t.size());
  EXPECT_FALSE(t.holds(beyond));
  EXPECT_THROW(t.nameOf(beyond), std::out_of_range);
  EXPECT_THROW(t.add("design:class", beyond), std::invalid_argument);
  EXPECT_FALSE(t.isA(beyond, place(t, "static")));
}

/// Descent holds past 64 kinds: the ancestors' bits grow with the table.
TEST(TestKindTable, DescentHoldsPastSixtyFourKinds) {
  KindTable t = KindTable::entities();
  KindId parent = place(t, "static");
  std::vector<KindId> chain;
  for (int i = 0; i < 200; ++i) chain.push_back(parent = t.add("deep:k" + std::to_string(i), parent));  // a chain 200 deep
  EXPECT_EQ(t.size(), k::entityBases().size() + 200);
  EXPECT_TRUE(t.isA(chain[199], place(t, "static")));
  EXPECT_TRUE(t.isA(chain[199], chain[70]));
  EXPECT_FALSE(t.isA(chain[70], chain[199]));
  EXPECT_FALSE(t.isA(chain[199], place(t, "logic")));
  EXPECT_EQ(t.descendantsOf(chain[150]).size(), 50u);
}

}  // namespace
