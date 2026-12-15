#include <gtest/gtest.h>

#include <string>

#include "drift/core/delta/FieldHash.hpp"

namespace {

using drift::core::delta::FieldClasses;
using drift::core::delta::FieldHash;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Perspective;

/// A text's hash is pinned: a hash one run writes compares with another's, on every platform (REQ-01405-1).
TEST(TestFieldHash, ATextsHashIsTheSameOnEveryRun) {
  EXPECT_EQ(FieldHash::text(""), FieldHash::text(std::string()));
  EXPECT_EQ(FieldHash::text("class"), 0x1d5e508aa00ac26bULL) << std::hex << FieldHash::text("class");
  EXPECT_NE(FieldHash::text("a"), FieldHash::text("b"));
}

/// mix keeps the order of what it mixes (REQ-01405-1).
TEST(TestFieldHash, MixKeepsTheOrder) {
  const auto a = FieldHash::text("a"), b = FieldHash::text("b");
  EXPECT_NE(FieldHash::mix(a, b), FieldHash::mix(b, a));
  EXPECT_EQ(FieldHash::mix(a, b), FieldHash::mix(a, b));
}

/// An entity's hash reads its kind and the fields of the classes asked, not its key nor how its texts split
/// (REQ-01405-1).
TEST(TestFieldHash, AnEntitysHashReadsItsKindAndTheFieldsAskedNotItsKey) {
  FactBase facts;
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.kind("enum", Perspective::Static, Containment::Keyed);
  facts.field("class", "a", FieldClass::Semantic);
  facts.field("class", "b", FieldClass::Prose);
  facts.field("class", "at", FieldClass::Cosmetic);
  facts.entity("one", "class", "");
  facts.entity("two", "class", "");
  facts.entity("three", "class", "");
  facts.entity("four", "enum", "");
  facts.value("one", "a", "ab");
  facts.value("one", "b", "c");
  facts.value("one", "at", "f.ds:1");
  facts.value("two", "b", "c");  // written in another order, elsewhere
  facts.value("two", "a", "ab");
  facts.value("two", "at", "g.ds:9");
  facts.value("three", "a", "a");  // "a" + "bc": the same bytes split another way
  facts.value("three", "b", "bc");
  facts.seal();
  const auto one = facts.entityOf("one"), two = facts.entityOf("two"), three = facts.entityOf("three");
  EXPECT_EQ(FieldHash::of(facts, one, FieldClasses::content()), FieldHash::of(facts, two, FieldClasses::content()));
  EXPECT_NE(FieldHash::of(facts, one, FieldClasses::all()), FieldHash::of(facts, two, FieldClasses::all()));
  EXPECT_NE(FieldHash::of(facts, one, FieldClasses::cosmetic()), FieldHash::of(facts, two, FieldClasses::cosmetic()));
  EXPECT_NE(FieldHash::of(facts, one, FieldClasses::content()), FieldHash::of(facts, three, FieldClasses::content()));
  EXPECT_EQ(FieldHash::of(facts, one, FieldClasses::semantic()), FieldHash::of(facts, two, FieldClasses::semantic()));
  EXPECT_NE(FieldHash::of(facts, facts.entityOf("four"), FieldClasses()), FieldHash::of(facts, one, FieldClasses()));
}

/// The content an entity is compared by leaves a restated field out: it tells another field again, so two entities that
/// differ only there hash the same (DS-1206).
TEST(TestFieldHash, TheContentHashLeavesARestatedFieldOut) {
  FactBase facts;
  facts.kind("operation", Perspective::Static, Containment::Keyed);
  facts.field("operation", "params", FieldClass::Semantic);
  facts.field("operation", "@param.0", FieldClass::Restated);
  facts.entity("one", "operation", "");
  facts.entity("two", "operation", "");
  facts.value("one", "params", "n: int");
  facts.value("one", "@param.0", "n");
  facts.value("two", "params", "n: int");
  facts.value("two", "@param.0", "m");
  facts.seal();
  const std::uint32_t one = facts.entityOf("one"), two = facts.entityOf("two");
  EXPECT_EQ(FieldHash::of(facts, one, FieldClasses::content()), FieldHash::of(facts, two, FieldClasses::content()));
  EXPECT_NE(FieldHash::of(facts, one, FieldClasses::all()), FieldHash::of(facts, two, FieldClasses::all()));
  EXPECT_FALSE(FieldClasses::content().has(FieldClass::Restated));
}

}  // namespace
