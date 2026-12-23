// @verifies VER-01406-2
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/delta/ModelDelta.hpp"
#include "drift/core/delta/Print.hpp"
#include "drift/core/emit/JsonSink.hpp"
#include "drift/core/facts/FactBase.hpp"

namespace {

using drift::core::delta::EntityChange;
using drift::core::delta::FindingChange;
using drift::core::delta::ModelDelta;
using drift::core::delta::Print;
using drift::core::delta::RelationChange;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Perspective;
using Keys = std::vector<std::string>;

/// The words both versions declare, as a tool declares them.
void declare(FactBase& facts) {
  facts.kind("package", Perspective::Static, Containment::Keyed);
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.kind("enum", Perspective::Static, Containment::Keyed);
  facts.relationKind("uses", true);
  facts.relationKind("depends", false);
  for (const char* kind : {"class", "enum"}) {
    facts.field(kind, "title", FieldClass::Prose);
    facts.field(kind, "stereotype", FieldClass::Semantic);
    facts.field(kind, "at", FieldClass::Cosmetic);
  }
}

/// The earlier version: a package with four classes, two derived uses of one relation, a finding on C.
void before(FactBase& facts) {
  declare(facts);
  facts.entity("p", "package", "");
  for (const char* key : {"p::A", "p::B", "p::C", "p::K"}) facts.entity(key, "class", "p");
  facts.value("p::A", "title", "A"), facts.value("p::A", "at", "a.ds:1");
  facts.value("p::B", "title", "B"), facts.value("p::B", "at", "a.ds:5");
  facts.value("p::C", "title", "C");
  facts.value("p::K", "title", "K");
  facts.relation("uses", "p::A", "p::B", "");
  facts.relation("uses", "p::A", "p::B", "");
  facts.relation("depends", "p::B", "p::C", "1..*");
  facts.finding("W-LONELY", "warning", "p::C", {"p::C"}, "C is alone", "a.ds:9");
  facts.seal();
}

/// The later version, written in another order: A moved, B retitled and given a stereotype, C gone, D new, K now an
/// enum; one use fewer, a relation to D, the finding on C gone and one on D binding D and A.
void after(FactBase& facts) {
  declare(facts);
  facts.entity("p::D", "class", "p");
  facts.entity("p::K", "enum", "p");
  facts.entity("p::B", "class", "p");
  facts.entity("p::A", "class", "p");
  facts.entity("p", "package", "");
  facts.value("p::B", "stereotype", "entity"), facts.value("p::B", "at", "a.ds:5"), facts.value("p::B", "title", "B!");
  facts.value("p::A", "at", "a.ds:3"), facts.value("p::A", "title", "A");
  facts.value("p::D", "title", "D");
  facts.value("p::K", "title", "K");
  facts.relation("depends", "p::A", "p::D", "");
  facts.relation("uses", "p::A", "p::B", "");
  facts.finding("W-LONELY", "warning", "p::D", {"p::D", "p::A"}, "D is alone", "b.ds:1");
  facts.seal();
}

/// Two versions give what changed between them: entities added, removed, changed with the fields that changed (a kind
/// named when it changed) and moved when only where they are written changed; relations and findings added and removed,
/// counted, a relation with its derived mark and a finding without its place (REQ-01406-2).
TEST(TestModelDeltas, TwoVersionsGiveWhatChangedBetweenThem) {
  FactBase was, is;
  before(was), after(is);
  const ModelDelta delta = Print::diff(Print(was), Print(is));
  EXPECT_EQ(delta.added, (Keys{"p::D"}));
  EXPECT_EQ(delta.removed, (Keys{"p::C"}));
  EXPECT_EQ(delta.moved, (Keys{"p::A"}));
  ASSERT_EQ(delta.changed.size(), 2u);
  EXPECT_EQ(delta.changed[0].key, "p::B");
  EXPECT_EQ(delta.changed[0].fields, (Keys{"stereotype", "title"}));
  EXPECT_EQ(delta.changed[1].key, "p::K");
  EXPECT_EQ(delta.changed[1].kind, "enum");
  EXPECT_EQ(delta.changed[1].fields, (Keys{"kind"}));
  ASSERT_EQ(delta.relationsAdded.size(), 1u);
  EXPECT_EQ(delta.relationsAdded[0].kind, "depends");
  EXPECT_EQ(delta.relationsAdded[0].to, "p::D");
  EXPECT_FALSE(delta.relationsAdded[0].derived);
  ASSERT_EQ(delta.relationsRemoved.size(), 2u);
  EXPECT_EQ(delta.relationsRemoved[0].kind, "depends");
  EXPECT_EQ(delta.relationsRemoved[0].qualifier, "1..*");
  EXPECT_EQ(delta.relationsRemoved[1].kind, "uses");
  EXPECT_TRUE(delta.relationsRemoved[1].derived);
  EXPECT_EQ(delta.relationsRemoved[1].count, 1u);  // two uses before, one after
  ASSERT_EQ(delta.findingsAdded.size(), 1u);
  EXPECT_EQ(delta.findingsAdded[0].subject, "p::D");
  EXPECT_EQ(delta.findingsAdded[0].bound, (Keys{"p::A", "p::D"}));  // a set: sorted, whatever order written (DS-1068)
  ASSERT_EQ(delta.findingsRemoved.size(), 1u);
  EXPECT_EQ(delta.findingsRemoved[0].message, "C is alone");
  EXPECT_FALSE(delta.unchanged());
}

/// A version compared with itself, or with the same facts written in another order, holds no change; the earlier
/// version's base may be gone once its print is taken (REQ-01406-2).
TEST(TestModelDeltas, AVersionComparedWithItselfHoldsNoChange) {
  FactBase is, again;
  after(is), after(again);
  const Print earlier = [] {
    FactBase gone;
    after(gone);
    return Print(gone);
  }();
  for (const ModelDelta& delta : {Print::diff(Print(is), Print(again)), Print::diff(earlier, Print(is))}) {
    EXPECT_TRUE(delta.unchanged());
    EXPECT_TRUE(delta.moved.empty());
  }
  FactBase open;
  declare(open);
  EXPECT_THROW(Print{open}, std::invalid_argument);
}

/// The delta written as JSON through a sink: one record, its fields in byte order, every list in the order of its keys
/// (REQ-01407-2).
// @verifies VER-01407-2
TEST(TestModelDeltas, TheDeltaIsWrittenAsJsonThroughASink) {
  ModelDelta delta;
  delta.added = {"p::D"};
  delta.changed = {EntityChange{"p::B", "class", {"title"}}};
  delta.moved = {"p::A"};
  delta.relationsRemoved = {RelationChange{"uses", "p::A", "p::B", "", true, 2}};
  delta.findingsAdded = {FindingChange{"W-X", "warning", "p::D", "D", {"p::D", "p::A"}, 1, "", "", "facts", {"p::D"}}};
  delta.findingsChanged = {FindingChange{"W-Y", "error", "p::B", "B again", {"p::B"}, 1, "warning", "B", "engine", {}}};
  drift::core::emit::JsonSink sink(false);
  delta.emit(sink);
  sink.described("model delta");
  EXPECT_EQ(sink.result(),
            "{\"entities\":{\"added\":[\"p::D\"],\"changed\":[{\"fields\":[\"title\"],\"key\":\"p::B\",\"kind\":\"class\"}],"
            "\"moved\":[\"p::A\"],\"removed\":[]},"
            "\"findings\":{\"added\":[{\"bound\":[\"p::D\",\"p::A\"],\"cause\":\"facts\",\"code\":\"W-X\",\"count\":1,"
            "\"keys\":[\"p::D\"],\"message\":\"D\",\"severity\":\"warning\",\"subject\":\"p::D\"}],"
            "\"changed\":[{\"bound\":[\"p::B\"],\"cause\":\"engine\",\"code\":\"W-Y\",\"count\":1,\"keys\":[],"
            "\"message\":\"B again\",\"severity\":\"error\",\"subject\":\"p::B\",\"wasMessage\":\"B\",\"wasSeverity\":\"warning\"}],"
            "\"removed\":[]},"
            "\"relations\":{\"added\":[],\"removed\":[{\"count\":2,\"derived\":true,\"from\":\"p::A\",\"kind\":\"uses\","
            "\"qualifier\":\"\",\"to\":\"p::B\"}]}}");
}

/// One class written at `at`, as a tool writes where it is.
FactBase writtenAt(const std::string& at) {
  FactBase facts;
  declare(facts);
  facts.entity("p", "package", "");
  facts.entity("p::A", "class", "p");
  facts.value("p::A", "title", "A"), facts.value("p::A", "at", at);
  facts.seal();
  return facts;
}

/// A place in the place format counts by its file: one that only shifts line or column, as every member below an
/// edit does, is no change at all; one in another file is moved; any other cosmetic text counts whole (DS-1157,
/// REQ-01406-2).
TEST(TestModelDeltas, APlaceCountsByItsFileNotItsLineOrColumn) {
  const ModelDelta shifted = Print::diff(Print(writtenAt("a.ds:3:1")), Print(writtenAt("a.ds:9:4")));
  EXPECT_TRUE(shifted.moved.empty());
  EXPECT_TRUE(shifted.changed.empty());
  const ModelDelta elsewhere = Print::diff(Print(writtenAt("a.ds:3:1")), Print(writtenAt("b.ds:3:1")));
  EXPECT_EQ(elsewhere.moved, (Keys{"p::A"}));
  const ModelDelta other = Print::diff(Print(writtenAt("left")), Print(writtenAt("right")));
  EXPECT_EQ(other.moved, (Keys{"p::A"}));
}

}  // namespace
