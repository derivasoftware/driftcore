#include <gtest/gtest.h>

#include <stdexcept>

#include "drift/core/delta/FieldHash.hpp"
#include "drift/core/delta/Print.hpp"
#include "drift/core/facts/FactBase.hpp"

namespace {

using drift::core::delta::Print;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Perspective;

/// A print holds every entity, relation and finding of the base it is taken from, and refuses a base not sealed
/// (REQ-01406-2).
TEST(TestPrint, HoldsEveryEntityRelationAndFindingOfItsBase) {
  FactBase facts;
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.relationKind("uses", true);
  facts.field("class", "title", FieldClass::Prose);
  facts.entity("A", "class", "");
  facts.entity("B", "class", "");
  facts.value("A", "title", "a");
  facts.relation("uses", "A", "B", "");
  facts.relation("uses", "A", "B", "");
  EXPECT_THROW(Print{facts}, std::invalid_argument);
  facts.finding("W", "warning", "A", {}, "m", "f:1");
  facts.seal();
  const Print print(facts);
  EXPECT_EQ(print.entities(), 2u);
  EXPECT_EQ(print.relations(), 2u);
  EXPECT_EQ(print.findings(), 1u);
  EXPECT_TRUE(Print::diff(print, print).unchanged());
}

/// A field that appears, one that goes and one whose text changes are each named; a parent that changes is named as
/// parent (REQ-01406-2).
TEST(TestPrint, NamesTheFieldsThatAppearGoOrChangeAndAParentThatChanges) {
  const auto version = [](bool later) {
    FactBase facts;
    facts.kind("class", Perspective::Static, Containment::Keyed);
    for (const char* f : {"a", "b", "c"}) facts.field("class", f, FieldClass::Semantic);
    facts.entity("X", "class", later ? "q" : "p");
    if (!later) facts.value("X", "a", "1");
    facts.value("X", "b", later ? "2!" : "2");
    if (later) facts.value("X", "c", "3");
    facts.seal();
    return Print(facts);
  };
  const auto delta = Print::diff(version(false), version(true));
  ASSERT_EQ(delta.changed.size(), 1u);
  EXPECT_EQ(delta.changed[0].fields, (std::vector<std::string>{"a", "b", "c", "parent"}));
}

/// The print's content and cosmetic hashes are FieldHash::of's, over every class but cosmetic and over cosmetic: an
/// entity whose cosmetic field alone changes is moved, and one whose content field changes is changed (REQ-01406-2).
TEST(TestPrint, ReadsContentAndCosmeticAsFieldHashDoes) {
  const auto version = [](const char* title, const char* at) {
    FactBase facts;
    facts.kind("class", Perspective::Static, Containment::Keyed);
    facts.field("class", "title", FieldClass::Prose);
    facts.field("class", "at", FieldClass::Cosmetic);
    facts.field("class", "kindOf", FieldClass::Derived);
    facts.entity("X", "class", "");
    facts.value("X", "kindOf", "d");
    facts.value("X", "at", at);
    facts.value("X", "title", title);
    facts.seal();
    return Print(facts);
  };
  EXPECT_EQ(Print::diff(version("t", "f:1"), version("t", "f:2")).moved, (std::vector<std::string>{"X"}));
  EXPECT_TRUE(Print::diff(version("t", "f:1"), version("t", "f:2")).changed.empty());
  EXPECT_EQ(Print::diff(version("t", "f:1"), version("u", "f:1")).changed.size(), 1u);
  EXPECT_TRUE(Print::diff(version("t", "f:1"), version("u", "f:1")).moved.empty());
}

/// A restated field tells another one again item by item: when it changes with the field it tells, the change is named
/// once, by that field, and a restated field alone changes nothing (DS-1206).
TEST(TestPrint, ARestatedFieldIsNeverAChangeOfItsOwn) {
  const auto version = [](const char* params, const char* first) {
    FactBase facts;
    facts.kind("operation", Perspective::Static, Containment::Keyed);
    facts.field("operation", "params", FieldClass::Semantic);
    facts.field("operation", "@param.0", FieldClass::Restated);
    facts.entity("put", "operation", "");
    facts.value("put", "params", params);
    facts.value("put", "@param.0", first);
    facts.seal();
    return Print(facts);
  };
  const auto renamed = Print::diff(version("prices: int", "prices"), version("costs: int", "costs"));
  ASSERT_EQ(renamed.changed.size(), 1u);
  EXPECT_EQ(renamed.changed[0].fields, (std::vector<std::string>{"params"}));
  EXPECT_TRUE(Print::diff(version("prices: int", "prices"), version("prices: int", "other")).unchanged());
}

}  // namespace
