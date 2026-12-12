#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/delta/LadderSide.hpp"
#include "drift/core/delta/NoHints.hpp"
#include "drift/core/facts/FactBase.hpp"

namespace {

using drift::core::delta::LadderSide;
using drift::core::delta::Neighbour;
using drift::core::delta::NoHints;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Perspective;

// Written out of key order on purpose: p::B before p::A, and step 1 before step 0.
void write(FactBase& f, const std::string& cls) {
  f.kind("package", Perspective::Static, Containment::Keyed);
  f.kind("class", Perspective::Static, Containment::Keyed);
  f.kind("sequence", Perspective::Dynamic, Containment::Ordered);
  f.kind("message", Perspective::Dynamic, Containment::Keyed);
  f.relationKind("uses", false);
  f.field("class", "doc", FieldClass::Prose);
  f.field("class", "stereotype", FieldClass::Semantic);
  f.field("message", "text", FieldClass::Semantic);
  f.entity("p", "package", "");
  f.entity("p::B", "class", "p");
  f.entity(cls, "class", "p");
  f.value(cls, "stereotype", "entity");
  f.value(cls, "doc", "says nothing that counts");
  f.relation("uses", "p::B", cls, "");
  f.entity("p::s", "sequence", "p");
  f.entity("p::s::1", "message", "p::s");
  f.value("p::s::1", "text", "second written first");
  f.entity("p::s::0", "message", "p::s");
  f.value("p::s::0", "text", "written second");
  f.seal();
}

class TestLadderSide : public ::testing::Test {
 protected:
  NoHints hints;
  FactBase facts;
  void SetUp() override { write(facts, "p::A"); }
};

/// Entities and keyed children are walked by key, ordered children in the order written, never by row (REQ-01475-1).
TEST_F(TestLadderSide, WalksEntitiesAndKeyedChildrenByKeyAndStepsAsWritten) {
  const LadderSide side(facts, hints, drift::core::delta::Side::Before);
  std::vector<std::string> keys;
  for (auto row : side.entities()) keys.emplace_back(side.key(row));
  EXPECT_EQ(keys, (std::vector<std::string>{"p", "p::A", "p::B", "p::s", "p::s::0", "p::s::1"}));
  std::vector<std::string> kids;
  for (auto row : side.keyedChildren(side.rowOf("p"))) kids.emplace_back(side.key(row));
  EXPECT_EQ(kids, (std::vector<std::string>{"p::A", "p::B", "p::s"}));
  std::vector<std::string> steps;
  for (auto row : side.orderedChildren(side.rowOf("p::s"))) steps.emplace_back(side.key(row));
  EXPECT_EQ(steps, (std::vector<std::string>{"p::s::1", "p::s::0"}));
  EXPECT_TRUE(side.ordered(side.rowOf("p::s::0")));
  EXPECT_FALSE(side.ordered(side.rowOf("p::A")));
  EXPECT_TRUE(side.positional(side.rowOf("p::s::0")));
  EXPECT_FALSE(side.positional(side.rowOf("p::s")));
  EXPECT_EQ(side.rowOf("p::none"), FactBase::none());
}

/// Content leaves out the entity's own key and its prose; weight counts semantic fields and descendants
/// (REQ-01472-1).
TEST_F(TestLadderSide, ContentLeavesOutTheKeyAndProseAndWeightCountsWhatStates) {
  FactBase renamed;
  write(renamed, "p::Z");
  const LadderSide a(facts, hints, drift::core::delta::Side::Before);
  const LadderSide b(renamed, hints, drift::core::delta::Side::After);
  EXPECT_EQ(a.content(a.rowOf("p::A")), b.content(b.rowOf("p::Z")));
  EXPECT_NE(a.content(a.rowOf("p::A")), a.content(a.rowOf("p::B")));
  EXPECT_EQ(a.weight(a.rowOf("p::A")), 1u);                  // stereotype; doc is prose
  EXPECT_EQ(a.weight(a.rowOf("p::s")), 4u);                  // two steps, a text each
}

/// An ordered child's signature leaves out its name, which is its position (REQ-01471-1).
TEST_F(TestLadderSide, AStepsSignatureLeavesOutItsPosition) {
  FactBase moved;
  moved.kind("sequence", Perspective::Dynamic, Containment::Ordered);
  moved.kind("message", Perspective::Dynamic, Containment::Keyed);
  moved.field("message", "text", FieldClass::Semantic);
  moved.entity("s", "sequence", "");
  moved.entity("s::0", "message", "s");
  moved.value("s::0", "text", "same");
  moved.entity("s::1", "message", "s");
  moved.value("s::1", "text", "same");
  moved.seal();
  const LadderSide side(moved, hints, drift::core::delta::Side::Before);
  EXPECT_EQ(side.signature(side.rowOf("s::0")), side.signature(side.rowOf("s::1")));
}

/// Neighbours are the relations both ways and containment, sorted, each once (REQ-01473-1).
TEST_F(TestLadderSide, ListsRelationsBothWaysAndContainmentSorted) {
  const LadderSide side(facts, hints, drift::core::delta::Side::Before);
  const auto a = side.rowOf("p::A");
  std::vector<Neighbour> nbs(side.neighboursBegin(a), side.neighboursEnd(a));
  ASSERT_EQ(nbs.size(), 2u);
  EXPECT_EQ(nbs[0].relation, "contains");
  EXPECT_EQ(nbs[0].direction, '<');
  EXPECT_EQ(nbs[0].other, side.rowOf("p"));
  EXPECT_EQ(nbs[1].relation, "uses");
  EXPECT_EQ(nbs[1].direction, '<');
  EXPECT_EQ(nbs[1].other, side.rowOf("p::B"));
}

}  // namespace
