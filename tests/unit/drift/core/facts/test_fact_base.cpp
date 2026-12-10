#include <gtest/gtest.h>

#include <optional>
#include <stdexcept>
#include <string_view>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/facts/FactBase.hpp"
#include "drift/core/memory/Misuse.hpp"

namespace {

using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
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
    facts.field("class", "title", FieldClass::Prose);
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
  EXPECT_FACTS_MISUSE(facts.field("class", "owner", FieldClass::Semantic), "FactBase::field");
  EXPECT_FACTS_MISUSE(facts.entity("shop::Line", "class", "shop"), "FactBase::entity");
  EXPECT_FACTS_MISUSE(facts.entity("shop::Line", 0u, "shop"), "FactBase::entity");
  EXPECT_FACTS_MISUSE(facts.value("shop::Cart", "title", "t"), "FactBase::value");
  EXPECT_FACTS_MISUSE(facts.value(0u, 0u, "t"), "FactBase::value");
  EXPECT_FACTS_MISUSE(facts.relation("refs", "shop::Cart", "shop::Line", ""), "FactBase::relation");
  EXPECT_FACTS_MISUSE(facts.relation(0u, "shop::Cart", "shop::Line", ""), "FactBase::relation");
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

/// A value written by its entity's row and a field of its kind reads back as one written by key; a row past the base,
/// a field of another kind and a field twice are refused (DS-1036).
TEST(TestFactBase, AValueWrittenByRowsReadsAsOneWrittenByKey) {
  FactBase facts;
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.kind("enum", Perspective::Static, Containment::Keyed);
  facts.field("class", "title", FieldClass::Prose);
  const std::uint32_t enumTitle = facts.field("enum", "title", FieldClass::Prose);
  const std::uint32_t row = facts.entity("A", "class", "");
  const std::uint32_t title = facts.fieldOf(facts.kindOf(row), "title");
  EXPECT_EQ(facts.fieldOf(facts.kindOf(row), "nothing"), FactBase::none());
  EXPECT_EQ(facts.fieldOf(99, "title"), FactBase::none());
  facts.value(row, title, "a");
  EXPECT_THROW(facts.value(row, title, "again"), std::invalid_argument);
  EXPECT_THROW(facts.value(row, enumTitle, "b"), std::invalid_argument);
  EXPECT_THROW(facts.value(7, title, "c"), std::invalid_argument);
  facts.seal();
  EXPECT_EQ(facts.valueOf(row, "title"), std::optional<std::string_view>("a"));
}

/// The ids of a base's texts are their ids in names(), none where the text is empty, so a reader copying names() once
/// reads every text by id (DS-1036).
TEST(TestFactBase, EveryTextIsReadByItsIdInNames) {
  FactBase facts;
  const std::uint32_t kind = facts.kind("class", Perspective::Static, Containment::Keyed);
  const std::uint32_t field = facts.field("class", "title", FieldClass::Prose);
  const std::uint32_t uses = facts.relationKind("uses", false);
  facts.entity("p", "class", "");
  const std::uint32_t a = facts.entity("p::A", "class", "p");
  facts.value("p::A", "title", "A");
  const std::uint32_t r = facts.relation("uses", "p::A", "p", "");
  const std::uint32_t f = facts.finding("W", "warning", "", {"p::A", "p"}, "m", "f:1");
  facts.seal();
  const auto& names = facts.names();
  EXPECT_EQ(names.view(facts.kindNameId(kind)), "class");
  EXPECT_EQ(names.view(facts.fieldNameId(field)), "title");
  EXPECT_EQ(names.view(facts.relationKindNameId(uses)), "uses");
  EXPECT_EQ(names.view(facts.keyId(a)), "p::A");
  EXPECT_EQ(names.view(facts.parentKeyId(a)), "p");
  EXPECT_EQ(facts.parentKeyId(facts.entityOf("p")), FactBase::none());
  ASSERT_EQ(facts.valueIds(a).size(), 1u);
  EXPECT_EQ(facts.valueIds(a)[0].first, field);
  EXPECT_EQ(names.view(facts.valueIds(a)[0].second), "A");
  EXPECT_EQ(names.view(facts.fromId(r)), "p::A");
  EXPECT_EQ(names.view(facts.toId(r)), "p");
  EXPECT_EQ(facts.qualifierId(r), FactBase::none());
  EXPECT_EQ(names.view(facts.codeId(f)), "W");
  EXPECT_EQ(names.view(facts.severityId(f)), "warning");
  EXPECT_EQ(facts.subjectId(f), FactBase::none());
  EXPECT_EQ(names.view(facts.messageId(f)), "m");
  ASSERT_EQ(facts.boundIds(f).size(), 2u);
  EXPECT_EQ(names.view(facts.boundIds(f)[1]), "p");
}

/// An entity and a relation written by their kind's row read back as ones written by name; a row past the kinds and
/// a key twice are refused, and a refused key leaves the base as it was (DS-1056).
TEST(TestFactBase, AnEntityAndARelationWrittenByRowsReadAsOnesWrittenByName) {
  FactBase facts;
  const std::uint32_t cls = facts.kind("class", Perspective::Static, Containment::Keyed);
  const std::uint32_t uses = facts.relationKind("uses", false);
  const std::uint32_t a = facts.entity("p::A", cls, "p");
  EXPECT_EQ(facts.entity("p::B", "class", "p"), a + 1);
  EXPECT_THROW(facts.entity("p::A", cls, "p"), std::invalid_argument);
  EXPECT_THROW(facts.entity("p::C", 7u, "p"), std::invalid_argument);
  const std::uint32_t names = facts.names().size();
  EXPECT_THROW(facts.entity("p::B", "class", ""), std::invalid_argument);
  EXPECT_EQ(facts.names().size(), names);  // a key twice adds no text
  const std::uint32_t r = facts.relation(uses, "p::A", "p::B", "*");
  EXPECT_THROW(facts.relation(9u, "p::A", "p::B", ""), std::invalid_argument);
  facts.seal();
  EXPECT_EQ(facts.entities(), 2u);
  EXPECT_EQ(facts.kindOf(a), cls);
  EXPECT_EQ(facts.parentKey(a), "p");
  EXPECT_EQ(facts.relations(), 1u);
  EXPECT_EQ(facts.relationKindOf(r), uses);
  EXPECT_EQ(facts.qualifier(r), "*");
  EXPECT_EQ(facts.outgoing(uses, "p::A").size(), 1u);
}

}  // namespace
