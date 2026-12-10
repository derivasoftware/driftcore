#include <gtest/gtest.h>

#include <stdexcept>
#include <cstdint>
#include <string>

#include "drift/core/delta/Patch.hpp"
#include "drift/core/facts/FactBase.hpp"
#include "drift/core/memory/Strings.hpp"

namespace {

using drift::core::delta::Patch;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Frame;
using drift::core::facts::Perspective;
using drift::core::memory::Strings;

/// A version of two classes, A then B, B's title as given, sealed.
FactBase version(const std::string& title, const std::string& revision = "r") {
  FactBase facts;
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.field("class", "title", FieldClass::Prose);
  facts.entity("A", "class", "");
  facts.entity("B", "class", "");
  facts.value("B", "title", title);
  facts.frame(Frame{"tool", "1", revision, {}});
  facts.seal();
  return facts;
}

TEST(TestPatch, APatchHoldsOnlyTheEntityThatChangedWithItsText) {
  Strings names;
  const Patch patch = Patch::of(version("one"), version("two"), names);
  EXPECT_FALSE(patch.empty());
  EXPECT_FALSE(patch.wordsChanged());
  ASSERT_EQ(patch.written(), 1u);
  EXPECT_EQ(names.view(patch.writtenKey(0)), "B");
  EXPECT_FALSE(patch.writtenWhole(0));  // B keeps its kind, parent and fields: only its title, by position
  EXPECT_EQ(patch.writtenKind(0), Patch::none());
  ASSERT_EQ(patch.writtenValues(0).size(), 1u);
  EXPECT_EQ(patch.writtenValues(0)[0].first, 0u);
  EXPECT_EQ(names.view(patch.writtenValues(0)[0].second), "two");
  const std::uint32_t title = names.find("title");
  const auto values = patch.valuesOf(0, {{title, names.intern("one")}});
  ASSERT_EQ(values.size(), 1u);
  EXPECT_EQ(values[0].first, title);
  EXPECT_EQ(names.view(values[0].second), "two");
  EXPECT_THROW(patch.valuesOf(0, {}), std::invalid_argument);
  EXPECT_EQ(patch.writtenOf(names.find("B")), 0u);
  EXPECT_EQ(patch.writtenOf(names.intern("A")), Patch::none());
  EXPECT_FALSE(patch.isRemoved(names.find("A")));
  EXPECT_GT(patch.bytes(), 0u);
  EXPECT_LE(patch.fitted().bytes(), patch.bytes());
}

TEST(TestPatch, APatchFromNothingDeclaresTheWords) {
  Strings names;
  FactBase nothing;
  nothing.seal();
  const Patch patch = Patch::of(nothing, version("one"), names);
  EXPECT_TRUE(patch.wordsChanged());
  ASSERT_EQ(patch.fieldWords(), 1u);
  EXPECT_EQ(names.view(patch.fieldWordKind(0)), "class");
  EXPECT_EQ(names.view(patch.fieldWord(0)), "title");
  EXPECT_EQ(patch.fieldWordClass(0), FieldClass::Prose);
  ASSERT_EQ(patch.written(), 2u);
  EXPECT_TRUE(patch.writtenWhole(1));
  EXPECT_EQ(names.view(patch.writtenKind(1)), "class");
  EXPECT_EQ(patch.writtenParent(1), Patch::none());
  EXPECT_EQ(patch.valuesOf(1, {}), patch.writtenValues(1));
}

TEST(TestPatch, OnlyAnotherRevisionMovesNothing) {
  Strings names;
  EXPECT_TRUE(Patch::of(version("one", "r1"), version("one", "r2"), names).empty());
  FactBase next;
  Patch::of(version("one", "r1"), version("one", "r2"), names).apply(version("one", "r1"), names, next);
  EXPECT_EQ(next.frame().revision, "r2");
}

TEST(TestPatch, AVersionNotSealedOrWrittenToIsRefused) {
  Strings names;
  FactBase open;
  EXPECT_THROW(Patch::of(open, version("one"), names), std::invalid_argument);
  EXPECT_THROW(Patch::of(version("one"), open, names), std::invalid_argument);
  const Patch patch = Patch::of(version("one"), version("two"), names);
  FactBase written = version("one");
  EXPECT_THROW(patch.apply(version("one"), names, written), std::invalid_argument);
}

TEST(TestPatch, APatchAppliedToAnotherVersionIsRefused) {
  Strings names;
  FactBase other;
  other.kind("class", Perspective::Static, Containment::Keyed);
  other.field("class", "title", FieldClass::Prose);
  other.entity("Z", "class", "");
  other.seal();
  const Patch patch = Patch::of(version("one"), version("two"), names);
  FactBase next;
  EXPECT_THROW(patch.apply(other, names, next), std::invalid_argument);
}

}  // namespace
