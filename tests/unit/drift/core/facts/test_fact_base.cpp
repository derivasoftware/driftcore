#include <gtest/gtest.h>

#include "drift/core/facts/FactBase.hpp"
#include "drift/core/memory/Misuse.hpp"

namespace {

using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::Perspective;

// A misuse a checked build stops, naming where; a Release build does not check it.
#define EXPECT_FACTS_MISUSE(statement, where)                                        \
  do {                                                                               \
    if (!drift::core::memory::Misuse::kChecked) GTEST_SKIP() << "checked builds only"; \
    EXPECT_DEATH(statement, where);                                                  \
  } while (0)

class TestFactBaseMisuse : public ::testing::Test {
 protected:
  FactBase facts;
  void SetUp() override {
    facts.kind("class", Perspective::Static, Containment::Keyed);
    facts.relationKind("refs", false);
    facts.entity("shop::Cart", "class", "shop");
  }
};

/// A fact base made and sealed with nothing written holds no word, entity, relation, finding or text, and a key it
/// was never given is none, the same none its names give (REQ-01302-1).
TEST(TestFactBase, AnEmptyBaseHoldsNothingAndFindsNoKey) {
  FactBase facts;
  EXPECT_FALSE(facts.sealed());
  facts.seal();
  EXPECT_TRUE(facts.sealed());
  EXPECT_EQ(facts.kinds(), 0u);
  EXPECT_EQ(facts.relationKinds(), 0u);
  EXPECT_EQ(facts.fields(), 0u);
  EXPECT_EQ(facts.entities(), 0u);
  EXPECT_EQ(facts.relations(), 0u);
  EXPECT_EQ(facts.findings(), 0u);
  EXPECT_EQ(facts.names().size(), 0u);
  EXPECT_EQ(facts.entityOf("anything"), FactBase::none());
  EXPECT_EQ(FactBase::none(), drift::core::memory::Strings::none());
  EXPECT_EQ(facts.kindNamed("class"), FactBase::none());
  EXPECT_TRUE(facts.frame().tool.empty());
}

/// Once sealed a base is read only: every write, a word, a fact or the frame, is a misuse a checked build stops.
TEST_F(TestFactBaseMisuse, AWriteAfterSealIsStopped) {
  facts.seal();
  EXPECT_FACTS_MISUSE(facts.kind("enum", Perspective::Static, Containment::Keyed), "FactBase::kind");
  EXPECT_FACTS_MISUSE(facts.relationKind("owns", false), "FactBase::relationKind");
  EXPECT_FACTS_MISUSE(facts.entity("shop::Line", "class", "shop"), "FactBase::entity");
  EXPECT_FACTS_MISUSE(facts.relation("refs", "shop::Cart", "shop::Line", ""), "FactBase::relation");
  EXPECT_FACTS_MISUSE(facts.finding("W-X", "warning", "", {}, "m", ""), "FactBase::finding");
  EXPECT_FACTS_MISUSE(facts.frame({}), "FactBase::frame");
  EXPECT_FACTS_MISUSE(facts.seal(), "FactBase::seal");
}

/// What seal builds is not there before it: reading a parent, children, values or relations first is a misuse.
TEST_F(TestFactBaseMisuse, AReadOfWhatSealBuildsBeforeSealIsStopped) {
  EXPECT_FACTS_MISUSE(static_cast<void>(facts.parentOf(0)), "FactBase::parentOf");
  EXPECT_FACTS_MISUSE(static_cast<void>(facts.children(0)), "FactBase::children");
  EXPECT_FACTS_MISUSE(static_cast<void>(facts.values(0)), "FactBase::values");
  EXPECT_FACTS_MISUSE(static_cast<void>(facts.outgoing(0, "shop::Cart")), "FactBase::outgoing");
  EXPECT_FACTS_MISUSE(static_cast<void>(facts.incoming(0, "shop::Cart")), "FactBase::incoming");
}

}  // namespace
