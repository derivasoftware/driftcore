#include <gtest/gtest.h>

#include <initializer_list>
#include <stdexcept>
#include <string>

#include "drift/core/delta/Patch.hpp"
#include "drift/core/delta/Snapshot.hpp"
#include "drift/core/facts/FactBase.hpp"
#include "drift/core/memory/Strings.hpp"

namespace {

using drift::core::delta::Patch;
using drift::core::delta::Snapshot;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Frame;
using drift::core::facts::Perspective;
using drift::core::memory::Strings;

/// A version of the classes given, in that order, each with a title, a relation and a finding.
FactBase version(std::initializer_list<const char*> keys) {
  FactBase facts;
  facts.kind("class", Perspective::Static, Containment::Ordered);
  facts.relationKind("uses", false);
  facts.field("class", "title", FieldClass::Prose);
  for (const char* key : keys) {
    facts.entity(key, "class", "");
    facts.value(key, "title", std::string("the ") + key);
  }
  facts.relation("uses", *keys.begin(), "elsewhere", "");
  facts.finding("W-X", "warning", *keys.begin(), {*keys.begin()}, "loose", "");
  facts.frame(Frame{"tool", "1", "", {"design"}});
  facts.seal();
  return facts;
}

TEST(TestSnapshot, AVersionReadAsIdsIsWrittenBackAsItWas) {
  Strings names;
  const FactBase facts = version({"B", "A", "C"});
  const Snapshot snapshot = Snapshot::of(facts, names);
  EXPECT_EQ(snapshot.entities(), 3u);
  FactBase out;
  snapshot.write(names, out);
  ASSERT_EQ(out.entities(), 3u);
  EXPECT_EQ(out.key(0), "B");
  EXPECT_EQ(out.key(2), "C");
  EXPECT_EQ(out.valueOf(1, "title"), "the A");
  EXPECT_EQ(out.relations(), 1u);
  EXPECT_EQ(out.findings(), 1u);
  EXPECT_EQ(out.frame().roots.size(), 1u);
}

TEST(TestSnapshot, APatchMovesItToTheNextVersionInItsOrder) {
  Strings names;
  const FactBase before = version({"A", "B", "C"});
  const FactBase after = version({"C", "A", "D"});
  Snapshot snapshot = Snapshot::of(before, names);
  snapshot.advance(Patch::of(before, after, names));
  FactBase out;
  snapshot.write(names, out);
  ASSERT_EQ(out.entities(), 3u);
  EXPECT_EQ(out.key(0), "C");
  EXPECT_EQ(out.key(1), "A");
  EXPECT_EQ(out.key(2), "D");
  EXPECT_EQ(out.from(0), "C");
  EXPECT_EQ(out.subject(0), "C");
}

TEST(TestSnapshot, APatchTakenFromAnotherVersionIsRefused) {
  Strings names;
  const Patch patch = Patch::of(version({"A", "B"}), version({"A", "C"}), names);
  Snapshot other = Snapshot::of(version({"X"}), names);
  EXPECT_THROW(other.advance(patch), std::invalid_argument);
  Snapshot empty;
  EXPECT_THROW(empty.advance(patch), std::invalid_argument);
}

TEST(TestSnapshot, ABaseNotSealedOrAVersionWrittenToIsRefused) {
  Strings names;
  FactBase open;
  EXPECT_THROW(Snapshot::of(open, names), std::invalid_argument);
  FactBase written = version({"A"});
  EXPECT_THROW(Snapshot().write(names, written), std::invalid_argument);
  FactBase out;
  Snapshot().write(names, out);
  EXPECT_TRUE(out.sealed());
  EXPECT_EQ(out.entities(), 0u);
}

TEST(TestSnapshot, PlacesHeldSplitAreWrittenBackAsGiven) {
  Strings names;
  FactBase before;
  before.kind("class", Perspective::Static, Containment::Keyed);
  before.field("class", "at", FieldClass::Cosmetic);
  before.field("class", "title", FieldClass::Prose);
  before.entity("A", "class", "");
  before.value("A", "at", "design/a.ds:3:5");
  before.value("A", "title", "design/a.ds:3:5");  // not cosmetic: held whole
  before.finding("W-X", "warning", "A", {"A"}, "m", "design/a.ds:3:1");
  before.seal();
  FactBase after;
  after.kind("class", Perspective::Static, Containment::Keyed);
  after.field("class", "at", FieldClass::Cosmetic);
  after.field("class", "title", FieldClass::Prose);
  after.entity("A", "class", "");
  after.value("A", "at", "design/a.ds:4:5");
  after.value("A", "title", "design/a.ds:3:5");
  after.finding("W-X", "warning", "A", {"A"}, "m", "design/a.ds:4:1");
  after.seal();
  Snapshot snapshot = Snapshot::of(before, names);
  snapshot.advance(Patch::of(before, after, names));
  FactBase out;
  snapshot.write(names, out);
  EXPECT_EQ(out.valueOf(0, "at"), "design/a.ds:4:5");
  EXPECT_EQ(out.valueOf(0, "title"), "design/a.ds:3:5");
  EXPECT_EQ(out.place(0), "design/a.ds:4:1");
  EXPECT_EQ(names.find("design/a.ds:4:5"), Strings::none());
}

}  // namespace
