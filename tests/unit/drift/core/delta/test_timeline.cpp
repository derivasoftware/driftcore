#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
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

}  // namespace
