// @verifies VER-01302-1
#include <gtest/gtest.h>

#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "drift/core/facts/FactBase.hpp"

namespace {

using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Frame;
using drift::core::facts::Perspective;
using drift::core::memory::CsrRange;
using Keys = std::vector<std::string>;

/// A small design as a tool would write it: a package holding a class with two members in the order written, and a
/// sequence whose messages are kept in order; a relation into a key the version holds no entity for.
FactBase aDesign() {
  FactBase facts;
  facts.kind("package", Perspective::Static, Containment::Keyed);
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.kind("method", Perspective::Static, Containment::Keyed);
  facts.kind("sequence", Perspective::Dynamic, Containment::Ordered);
  facts.kind("message", Perspective::Dynamic, Containment::Keyed);
  facts.relationKind("satisfies", false);
  facts.relationKind("calls", true);
  facts.field("method", "signature", FieldClass::Semantic);
  facts.field("method", "note", FieldClass::Prose);
  facts.field("method", "location", FieldClass::Cosmetic);
  facts.field("class", "note", FieldClass::Prose);
  facts.field("message", "type", FieldClass::Derived);
  facts.entity("shop", "package", "");
  facts.entity("shop::Cart", "class", "shop");
  facts.entity("shop::Cart::total", "method", "shop::Cart");
  facts.entity("shop::Cart::add", "method", "shop::Cart");
  facts.entity("shop::Cart::checkout", "sequence", "shop::Cart");
  facts.entity("shop::Cart::checkout::m1", "message", "shop::Cart::checkout");
  facts.entity("shop::Cart::checkout::m0", "message", "shop::Cart::checkout");
  facts.value("shop::Cart::total", "signature", "total() -> Money");
  facts.value("shop::Cart::total", "note", "what the lines add up to");
  facts.relation("satisfies", "shop::Cart", "REQ-00004-2", "");
  facts.relation("calls", "shop::Cart::checkout::m0", "shop::Cart::total", "");
  facts.relation("calls", "shop::Cart::checkout::m1", "shop::Cart::total", "");
  facts.relation("calls", "shop::Cart::checkout::m1", "shop::Cart::total", "");
  return facts;
}

Keys keysOf(const FactBase& facts, CsrRange entities) {
  Keys out;
  for (const std::uint32_t e : entities) out.emplace_back(facts.key(e));
  return out;
}

std::string refusal(const std::function<void()>& write) {
  try {
    write();
  } catch (const std::invalid_argument& e) {
    return e.what();
  }
  return "";
}

/// The words a tool declares come back with what it said of each, a field is a kind's, one name a field of two
/// classes on two kinds, and
/// declaring one again the same way gives its row, another way is refused naming it (REQ-01301-1).
// @verifies VER-01301-1
TEST(TestFactBase, KeepsTheWordsAToolDeclaresAndRefusesOneDeclaredTwoWays) {
  FactBase facts = aDesign();
  const std::uint32_t sequence = facts.kind("sequence", Perspective::Dynamic, Containment::Ordered);
  EXPECT_EQ(facts.kindName(sequence), "sequence");
  EXPECT_EQ(facts.perspectiveOf(sequence), Perspective::Dynamic);
  EXPECT_EQ(facts.childrenOf(sequence), Containment::Ordered);
  EXPECT_EQ(facts.kinds(), 5u);
  const std::uint32_t calls = facts.relationKind("calls", true);
  EXPECT_EQ(facts.relationKindName(calls), "calls");
  EXPECT_TRUE(facts.derived(calls));
  EXPECT_FALSE(facts.derived(facts.relationKind("satisfies", false)));
  const std::uint32_t note = facts.field("method", "note", FieldClass::Prose);
  EXPECT_EQ(facts.classOf(note), FieldClass::Prose);
  EXPECT_EQ(facts.fieldName(note), "note");
  EXPECT_EQ(facts.kindName(facts.fieldKindOf(note)), "method");
  // one name, two kinds, two classes: a message's type is derived, an attribute's written
  facts.kind("attribute", Perspective::Static, Containment::Keyed);
  const std::uint32_t written = facts.field("attribute", "type", FieldClass::Semantic);
  EXPECT_EQ(facts.classOf(written), FieldClass::Semantic);
  EXPECT_EQ(facts.classOf(facts.fieldNamed("message", "type")), FieldClass::Derived);
  EXPECT_EQ(facts.fields(), 6u);
  const std::uint32_t asField = facts.field("method", "sequence", FieldClass::Semantic);  // a kind's name: no clash
  EXPECT_EQ(facts.fieldName(asField), "sequence");
  EXPECT_EQ(facts.kindNamed("sequence"), sequence);
  EXPECT_EQ(facts.relationKindNamed("calls"), calls);
  EXPECT_EQ(facts.fieldNamed("method", "sequence"), asField);
  EXPECT_EQ(facts.fieldNamed("class", "signature"), FactBase::none());
  EXPECT_EQ(facts.kindNamed("struct"), FactBase::none());
  EXPECT_NE(refusal([&] { facts.kind("sequence", Perspective::Dynamic, Containment::Keyed); }).find("'sequence'"),
            std::string::npos);
  EXPECT_NE(refusal([&] { facts.relationKind("calls", false); }).find("'calls'"), std::string::npos);
  EXPECT_NE(refusal([&] { facts.field("method", "note", FieldClass::Semantic); }).find("'method note'"),
            std::string::npos);
  EXPECT_NE(refusal([&] { facts.field("struct", "note", FieldClass::Prose); }).find("'struct'"), std::string::npos);
}

/// An entity is found by its key, with its kind and its parent; a key the version does not hold is none
/// (REQ-01302-1).
TEST(TestFactBase, AnswersEachEntityByItsKeyWithItsKindAndParent) {
  FactBase facts = aDesign();
  facts.seal();
  EXPECT_EQ(facts.entities(), 7u);
  const std::uint32_t total = facts.entityOf("shop::Cart::total");
  ASSERT_NE(total, FactBase::none());
  EXPECT_EQ(facts.key(total), "shop::Cart::total");
  EXPECT_EQ(facts.kindName(facts.kindOf(total)), "method");
  EXPECT_EQ(facts.parentKey(total), "shop::Cart");
  EXPECT_EQ(facts.parentOf(total), facts.entityOf("shop::Cart"));
  EXPECT_EQ(facts.parentKey(facts.entityOf("shop")), "");
  EXPECT_EQ(facts.parentOf(facts.entityOf("shop")), FactBase::none());
  EXPECT_EQ(facts.entityOf("shop::Basket"), FactBase::none());
  EXPECT_EQ(facts.entityOf("REQ-00004-2"), FactBase::none());  // named by a relation, not an entity
}

/// An entity's fields come in the order written, and one by its name; a field it does not carry, or no field at all,
/// is none (REQ-01304-1).
// @verifies VER-01304-1
TEST(TestFactBase, KeepsEachEntitysFieldsInTheOrderWritten) {
  FactBase facts = aDesign();
  facts.seal();
  const std::uint32_t total = facts.entityOf("shop::Cart::total");
  const auto values = facts.values(total);
  ASSERT_EQ(values.size(), 2u);
  EXPECT_EQ(facts.fieldName(values[0].first), "signature");
  EXPECT_EQ(values[0].second, "total() -> Money");
  EXPECT_EQ(facts.fieldName(values[1].first), "note");
  EXPECT_EQ(facts.valueOf(total, "note"), std::string_view("what the lines add up to"));
  EXPECT_FALSE(facts.valueOf(total, "location").has_value());
  EXPECT_FALSE(facts.valueOf(total, "no-such-field").has_value());
  EXPECT_TRUE(facts.values(facts.entityOf("shop")).empty());
}

/// Children come in the order written, whatever their keys say (a sequence's m1 written before m0 stays first); a
/// parent the version holds no entity for is kept as written, its entity none (REQ-01302-1).
TEST(TestFactBase, GivesChildrenInTheOrderWrittenAndKeepsAParentItHoldsNoEntityFor) {
  FactBase facts = aDesign();
  facts.kind("rule", Perspective::Logic, Containment::Keyed);
  facts.entity("other::Rule", "rule", "other");
  facts.seal();
  EXPECT_EQ(keysOf(facts, facts.children(facts.entityOf("shop::Cart"))),
            (Keys{"shop::Cart::total", "shop::Cart::add", "shop::Cart::checkout"}));
  EXPECT_EQ(keysOf(facts, facts.children(facts.entityOf("shop::Cart::checkout"))),
            (Keys{"shop::Cart::checkout::m1", "shop::Cart::checkout::m0"}));
  EXPECT_TRUE(facts.children(facts.entityOf("shop::Cart::total")).empty());
  const std::uint32_t rule = facts.entityOf("other::Rule");
  EXPECT_EQ(facts.parentKey(rule), "other");
  EXPECT_EQ(facts.parentOf(rule), FactBase::none());
  EXPECT_EQ(facts.perspectiveOf(facts.kindOf(rule)), Perspective::Logic);
}

/// A relation kind joins keys both ways, in the order written; an end that is no entity keeps its own name, the same
/// relation written twice is kept twice, and what qualifies a pair comes back as written (REQ-01303-1).
// @verifies VER-01303-1
TEST(TestFactBase, JoinsKeysBothWaysPerRelationKindKeepingEndsThatAreNoEntityAndRepeats) {
  FactBase facts = aDesign();
  facts.relationKind("owns", false);
  facts.relation("owns", "shop::Cart::lines", "shop::Line", "*");
  facts.seal();
  EXPECT_EQ(facts.relations(), 5u);
  const std::uint32_t calls = facts.relationKindNamed("calls");
  const CsrRange in = facts.incoming(calls, "shop::Cart::total");
  ASSERT_EQ(in.size(), 3u);
  std::vector<std::string_view> callers;
  for (const std::uint32_t r : in) callers.push_back(facts.from(r));
  EXPECT_EQ(callers, (std::vector<std::string_view>{"shop::Cart::checkout::m0", "shop::Cart::checkout::m1",
                                                    "shop::Cart::checkout::m1"}));
  const CsrRange out = facts.outgoing(calls, "shop::Cart::checkout::m1");
  ASSERT_EQ(out.size(), 2u);
  EXPECT_EQ(facts.to(*out.begin()), "shop::Cart::total");
  EXPECT_EQ(facts.relationKindName(facts.relationKindOf(*out.begin())), "calls");
  const CsrRange satisfied = facts.incoming(facts.relationKindNamed("satisfies"), "REQ-00004-2");
  ASSERT_EQ(satisfied.size(), 1u);
  EXPECT_EQ(facts.from(*satisfied.begin()), "shop::Cart");
  EXPECT_EQ(facts.qualifier(*satisfied.begin()), "");
  const CsrRange owns = facts.outgoing(facts.relationKindNamed("owns"), "shop::Cart::lines");
  ASSERT_EQ(owns.size(), 1u);
  EXPECT_EQ(facts.qualifier(*owns.begin()), "*");
  EXPECT_TRUE(facts.outgoing(calls, "shop::Cart").empty());
  EXPECT_TRUE(facts.outgoing(calls, "no such key").empty());
}

/// Findings keep their code, severity, subject, the keys they bind, message and place; the frame comes back as given
/// (REQ-01305-1).
// @verifies VER-01305-1
TEST(TestFactBase, KeepsFindingsWithTheKeysTheyBindAndTheFrame) {
  FactBase facts = aDesign();
  facts.finding("E-RULE-BROKEN", "error", "shop::Cart", {"shop::Cart", "shop::Cart::total"}, "a cart totals itself",
                "design/shop.ds:4:3");
  facts.finding("W-NO-TEST", "warning", "", {}, "no test reads the file", "design/shop.ds:1:1");
  facts.frame(Frame{"driftspec", "0.3.49", "3", {"design"}});
  facts.seal();
  ASSERT_EQ(facts.findings(), 2u);
  EXPECT_EQ(facts.code(0), "E-RULE-BROKEN");
  EXPECT_EQ(facts.severity(0), "error");
  EXPECT_EQ(facts.subject(0), "shop::Cart");
  EXPECT_EQ(facts.boundKeys(0), (std::vector<std::string_view>{"shop::Cart", "shop::Cart::total"}));
  EXPECT_EQ(facts.message(0), "a cart totals itself");
  EXPECT_EQ(facts.place(0), "design/shop.ds:4:3");
  EXPECT_EQ(facts.subject(1), "");
  EXPECT_TRUE(facts.boundKeys(1).empty());
  EXPECT_EQ(facts.frame().tool, "driftspec");
  EXPECT_EQ(facts.frame().engine, "0.3.49");
  EXPECT_EQ(facts.frame().revision, "3");
  EXPECT_EQ(facts.frame().roots, (std::vector<std::string>{"design"}));
  EXPECT_TRUE(facts.sealed());
}

/// A key twice or an undeclared kind is refused, the error naming it; what was written before stays (REQ-01302-1).
TEST(TestFactBase, RefusesAKeyTwiceOrAnUndeclaredKindNamingIt) {
  FactBase facts = aDesign();
  EXPECT_NE(refusal([&] { facts.entity("shop::Cart", "class", "shop"); }).find("'shop::Cart'"), std::string::npos);
  EXPECT_NE(refusal([&] { facts.entity("shop::Line", "struct", "shop"); }).find("'struct'"), std::string::npos);
  facts.seal();
  EXPECT_EQ(facts.entities(), 7u);
  EXPECT_EQ(facts.kindName(facts.kindOf(facts.entityOf("shop::Cart"))), "class");
}

/// A relation of an undeclared kind is refused, the error naming it (REQ-01303-1).
// @verifies VER-01303-1
TEST(TestFactBase, RefusesAnUndeclaredRelationKindNamingIt) {
  FactBase facts = aDesign();
  EXPECT_NE(refusal([&] { facts.relation("inherits", "a", "b", ""); }).find("'inherits'"), std::string::npos);
  facts.seal();
  EXPECT_EQ(facts.relations(), 4u);
}

/// A value on a key that is no entity, an undeclared field or a field twice on one entity is refused, the error
/// naming it; the value written first stays (REQ-01304-1).
// @verifies VER-01304-1
TEST(TestFactBase, RefusesAFieldTwiceAnUndeclaredFieldOrAValueOnNoEntityNamingIt) {
  FactBase facts = aDesign();
  EXPECT_NE(refusal([&] { facts.value("shop::Cart", "colour", "red"); }).find("'colour'"), std::string::npos);
  EXPECT_NE(refusal([&] { facts.value("shop::Cart", "signature", "x"); }).find("'signature'"), std::string::npos);
  EXPECT_NE(refusal([&] { facts.value("shop::Basket", "note", "x"); }).find("'shop::Basket'"), std::string::npos);
  EXPECT_NE(refusal([&] { facts.value("shop::Cart::total", "note", "again"); }).find("shop::Cart::total note"),
            std::string::npos);
  facts.seal();
  EXPECT_EQ(facts.valueOf(facts.entityOf("shop::Cart::total"), "note"), std::string_view("what the lines add up to"));
}

/// Two versions' bases are put into one id space through their names: the same key is one id there, whatever its
/// id in either base, so a delta compares keys, never a base's own ids (REQ-01306-1).
// @verifies VER-01306-1
TEST(TestFactBase, TwoBasesShareOneIdSpaceThroughTheirNames) {
  FactBase before = aDesign();
  FactBase after;
  after.kind("class", Perspective::Static, Containment::Keyed);
  after.entity("shop::Basket", "class", "shop");
  after.entity("shop::Cart", "class", "shop");
  before.seal();
  after.seal();
  const std::uint32_t inBefore = before.names().find("shop::Cart");
  const std::uint32_t inAfter = after.names().find("shop::Cart");
  EXPECT_NE(inBefore, inAfter);  // each base's own id
  drift::core::memory::Strings shared = before.names();
  const auto fromAfter = shared.absorb(after.names());
  EXPECT_EQ(fromAfter[inAfter], inBefore);
  EXPECT_EQ(shared.view(fromAfter[after.names().find("shop::Basket")]), "shop::Basket");
}

}  // namespace
