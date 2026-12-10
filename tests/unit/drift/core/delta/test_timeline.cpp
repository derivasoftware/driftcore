#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/delta/Timeline.hpp"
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

}  // namespace
