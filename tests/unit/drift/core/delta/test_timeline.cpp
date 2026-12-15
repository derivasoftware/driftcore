#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/delta/Ladder.hpp"
#include "drift/core/delta/IMatchHints.hpp"
#include "drift/core/delta/Timeline.hpp"
#include "drift/core/exec/ExecutorFactory.hpp"
#include "drift/core/facts/FactBase.hpp"

namespace {

using drift::core::delta::Happened;
using drift::core::delta::Timeline;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Perspective;

/// A version of one class A, its title and where it is written as given.
FactBase version(const std::string& title, const std::string& at = "a.ds:1", const std::string& kind = "class") {
  FactBase facts;
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.kind("enum", Perspective::Static, Containment::Keyed);
  for (const char* k : {"class", "enum"}) {
    facts.field(k, "title", FieldClass::Prose);
    facts.field(k, "at", FieldClass::Cosmetic);
  }
  facts.entity("A", kind, "");
  facts.value("A", "title", title);
  facts.value("A", "at", at);
  facts.seal();
  return facts;
}

TEST(TestTimeline, AnEmptyTimelineHoldsNoStepAndRefusesOne) {
  const Timeline timeline;
  EXPECT_EQ(timeline.steps(), 0u);
  EXPECT_THROW(timeline.at(0), std::invalid_argument);
  EXPECT_THROW(timeline.between(0, 0), std::invalid_argument);
  EXPECT_THROW(timeline.revisions(0), std::invalid_argument);
  EXPECT_TRUE(timeline.history("A").events.empty());
  EXPECT_GT(timeline.bytes(), 0u);
}

TEST(TestTimeline, AVersionNotSealedIsRefused) {
  Timeline timeline;
  EXPECT_THROW(timeline.append("r", FactBase{}), std::invalid_argument);
}

TEST(TestTimeline, AStepIsRebuiltAsAppended) {
  Timeline timeline;
  timeline.append("r0", version("one"));
  timeline.append("r1", version("two"));
  EXPECT_EQ(timeline.at(0).valueOf(0, "title"), "one");
  EXPECT_EQ(timeline.at(1).valueOf(0, "title"), "two");
  EXPECT_EQ(timeline.stepOf("r1"), 1u);
  EXPECT_THROW(timeline.between(0, 2), std::invalid_argument);
  EXPECT_EQ(timeline.between(0, 1).delta.changed.size(), 1u);
}

TEST(TestTimeline, AHistoryTellsAChangeFromAMoveAndNamesKindAndParent) {
  Timeline timeline;
  timeline.append("r0", version("one"));
  timeline.append("r1", version("one", "a.ds:9"));          // moved
  timeline.append("r2", version("one", "a.ds:9", "enum"));  // its kind
  const auto history = timeline.history("A");
  ASSERT_EQ(history.events.size(), 3u);
  EXPECT_EQ(history.events[1].happened, Happened::Moved);
  EXPECT_EQ(history.events[2].happened, Happened::Changed);
  EXPECT_EQ(history.events[2].fields, std::vector<std::string>{"kind"});
}

/// A version of one operation put: its params as written, and its first parameter told again, restated.
FactBase operation(const std::string& params, const std::string& first) {
  FactBase facts;
  facts.kind("operation", Perspective::Static, Containment::Keyed);
  facts.field("operation", "params", FieldClass::Semantic);
  facts.field("operation", "@param.0", FieldClass::Restated);
  facts.entity("put", "operation", "");
  facts.value("put", "params", params);
  facts.value("put", "@param.0", first);
  facts.seal();
  return facts;
}

/// A restated field is never a change of its own in a history: a parameter renamed is a change of params alone, and a
/// version where only the restated field differs is no step of the entity's at all (DS-1206).
TEST(TestTimeline, ARestatedFieldNeverMakesAVersionLookChanged) {
  Timeline timeline;
  timeline.append("r0", operation("prices: int", "prices"));
  timeline.append("r1", operation("costs: int", "costs"));  // renamed: params, and its restating
  timeline.append("r2", operation("costs: int", "other"));  // the restating alone
  const auto history = timeline.history("put");
  ASSERT_EQ(history.events.size(), 2u);
  EXPECT_EQ(history.events[1].happened, Happened::Changed);
  EXPECT_EQ(history.events[1].fields, std::vector<std::string>{"params"});
}

/// A version of one class under the key given, with two members, so the ladder can tell it by its content.
FactBase named(const std::string& key) {
  FactBase facts;
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.kind("enum", Perspective::Static, Containment::Keyed);
  facts.field("class", "title", FieldClass::Prose);
  facts.field("class", "at", FieldClass::Cosmetic);
  facts.entity(key, "class", "");
  facts.value(key, "title", "the cart");
  for (const char* member : {"add", "total"}) facts.entity(key + "::" + member, "enum", key);
  facts.seal();
  return facts;
}

/// A member's name is its key's last "::" segment.
class LastSegment : public drift::core::delta::IMatchHints {
 public:
  std::string name(std::string_view key, std::string_view) const override {
    const auto at = key.rfind("::");
    return std::string(at == std::string_view::npos ? key : key.substr(at + 2));
  }
  std::string lineage(std::string_view, std::string_view) const override { return {}; }
  bool related(std::string_view a, std::string_view b) const override { return a == b; }
};

TEST(TestTimeline, ATimelineGivenTheLadderKeepsOnlyThePairsWhoseKeysDiffer) {
  const LastSegment hints;
  const auto executor = drift::core::exec::ExecutorFactory::of(1);
  const drift::core::delta::Ladder ladder(*executor, hints);
  Timeline timeline(ladder);
  timeline.append("r0", named("Cart"));
  const std::size_t one = timeline.bytes();
  timeline.append("r1", named("Cart"));  // equal: no step, no pair
  timeline.append("r2", named("Basket"));
  EXPECT_EQ(timeline.steps(), 2u);
  EXPECT_GT(timeline.bytes(), one);
  const auto history = timeline.history("Cart");
  ASSERT_EQ(history.events.size(), 2u);
  EXPECT_EQ(history.events[1].happened, Happened::Matched);
  EXPECT_EQ(history.events[1].key, "Basket");
  EXPECT_EQ(timeline.history("Basket").events.size(), 2u);
  EXPECT_EQ(timeline.history("Basket::add").events.back().key, "Basket::add");
}

/// A version of a package P holding the boxes given, each with the members given, written at the line given.
FactBase shop(const std::vector<std::pair<std::string, std::vector<std::string>>>& boxes, const std::string& at = "1") {
  FactBase facts;
  facts.kind("package", Perspective::Static, Containment::Keyed);
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.kind("enum", Perspective::Static, Containment::Keyed);
  facts.field("class", "title", FieldClass::Prose);
  facts.field("class", "at", FieldClass::Cosmetic);
  facts.entity("P", "package", "");
  for (const auto& box : boxes) {
    facts.entity("P::" + box.first, "class", "P");
    facts.value("P::" + box.first, "title", "the " + box.first);
    facts.value("P::" + box.first, "at", "p.ds:" + at);
    for (const std::string& member : box.second) facts.entity("P::" + box.first + "::" + member, "enum", "P::" + box.first);
  }
  facts.seal();
  return facts;
}

TEST(TestTimeline, LivesFollowABoxFromAddedToRemovedAndBackAndLightItsMembersChanges) {
  Timeline timeline;
  timeline.append("r0", shop({{"Cart", {"add"}}}));
  timeline.append("r1", shop({{"Cart", {"add", "total"}}, {"Line", {}}}));  // a member lights Cart; a box is P's own
  timeline.append("r2", shop({{"Cart", {"add", "total"}}}, "9"));         // Line goes; Cart only moves
  timeline.append("r3", shop({{"Cart", {"add", "total"}}, {"Line", {}}}, "9"));  // Line again
  const auto lives = timeline.lives({"package", "class"});
  ASSERT_EQ(lives.steps(), 4u);
  ASSERT_EQ(lives.boxes(), 3u);  // P, Cart, Line
  EXPECT_EQ(lives.key(1), "P::Cart");
  EXPECT_EQ(lives.kind(1), "class");
  EXPECT_EQ(lives.parent(1), 0u);
  EXPECT_EQ(lives.parent(0), drift::core::delta::Lives::none());
  EXPECT_EQ(lives.weight(1), 3u);  // two members at most, plus one
  using Spans = std::vector<std::pair<std::uint32_t, std::uint32_t>>;
  EXPECT_EQ(lives.spans(1), (Spans{{0, 4}}));
  EXPECT_EQ(lives.spans(2), (Spans{{1, 2}, {3, 4}}));
  EXPECT_FALSE(lives.aliveAt(2, 2));
  using Touched = std::vector<std::pair<std::uint32_t, Happened>>;
  EXPECT_EQ(lives.touched(1), (Touched{{1, Happened::Changed}, {2, Happened::Added}}));
  EXPECT_EQ(lives.touched(2), (Touched{{1, Happened::Moved}, {2, Happened::Removed}}));
  EXPECT_EQ(lives.revision(3), "r3");
}

TEST(TestTimeline, LivesKeepOneBoxAcrossTheLaddersRename) {
  const LastSegment hints;
  const auto executor = drift::core::exec::ExecutorFactory::of(1);
  const drift::core::delta::Ladder ladder(*executor, hints);
  Timeline timeline(ladder);
  timeline.append("r0", named("Cart"));
  timeline.append("r1", named("Basket"));
  const auto lives = timeline.lives({"class"});
  ASSERT_EQ(lives.boxes(), 1u);
  EXPECT_EQ(lives.key(0), "Basket");
  EXPECT_EQ(lives.spans(0), (std::vector<std::pair<std::uint32_t, std::uint32_t>>{{0, 2}}));
  EXPECT_EQ(lives.touched(1), (std::vector<std::pair<std::uint32_t, Happened>>{{0, Happened::Matched}}));
  EXPECT_EQ(lives.was(0), (std::vector<std::pair<std::uint32_t, std::string_view>>{{1, "Cart"}}));
}

TEST(TestTimeline, LivesOfAKindNoVersionHoldsAreEmpty) {
  Timeline timeline;
  timeline.append("r0", version("one"));
  const auto lives = timeline.lives({"module"});
  EXPECT_EQ(lives.boxes(), 0u);
  EXPECT_EQ(lives.steps(), 1u);
  EXPECT_TRUE(lives.touched(0).empty());
}

TEST(TestTimeline, LivesLightBothBoxesAMemberMovesBetween) {
  FactBase before = shop({{"Cart", {"add"}}, {"Line", {}}});
  FactBase after;
  after.kind("package", Perspective::Static, Containment::Keyed);
  after.kind("class", Perspective::Static, Containment::Keyed);
  after.kind("enum", Perspective::Static, Containment::Keyed);
  after.field("class", "title", FieldClass::Prose);
  after.field("class", "at", FieldClass::Cosmetic);
  after.entity("P", "package", "");
  for (const char* box : {"Cart", "Line"}) {
    after.entity(std::string("P::") + box, "class", "P");
    after.value(std::string("P::") + box, "title", std::string("the ") + box);
    after.value(std::string("P::") + box, "at", "p.ds:1");
  }
  after.entity("P::Cart::add", "enum", "P::Line");  // the same key, now inside Line
  after.seal();
  Timeline timeline;
  timeline.append("r0", std::move(before));
  timeline.append("r1", std::move(after));
  const auto lives = timeline.lives({"package", "class"});
  EXPECT_EQ(lives.touched(1),
            (std::vector<std::pair<std::uint32_t, Happened>>{{1, Happened::Changed}, {2, Happened::Changed}}));
  EXPECT_EQ(lives.weight(2), 2u);  // Line held one direct member, plus one
}

}  // namespace
