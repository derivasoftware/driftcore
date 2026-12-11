#include <gtest/gtest.h>

#include <string>

#include "drift/core/delta/Lives.hpp"
#include "drift/core/delta/Timeline.hpp"
#include "drift/core/emit/JsonSink.hpp"
#include "drift/core/facts/FactBase.hpp"

namespace {

using drift::core::delta::Happened;
using drift::core::delta::Lives;
using drift::core::delta::Timeline;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::Perspective;

FactBase holding(bool line) {
  FactBase facts;
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.entity("Cart", "class", "");
  if (line) facts.entity("Line", "class", "");
  facts.seal();
  return facts;
}

TEST(TestLives, RemovedIsStrongestAndMovedWeakest) {
  EXPECT_GT(Lives::strength(Happened::Removed), Lives::strength(Happened::Added));
  EXPECT_GT(Lives::strength(Happened::Added), Lives::strength(Happened::Matched));
  EXPECT_GT(Lives::strength(Happened::Matched), Lives::strength(Happened::Changed));
  EXPECT_GT(Lives::strength(Happened::Changed), Lives::strength(Happened::Moved));
  EXPECT_EQ(Lives::nameOf(Happened::Matched), "matched");
}

TEST(TestLives, ItWritesStepsBoxesAndWhatEachStepTouched) {
  Timeline timeline;
  timeline.append("r0", holding(false));
  timeline.append("r1", holding(true));
  const Lives lives = timeline.lives({"class"});
  drift::core::emit::JsonSink sink(false);
  lives.write(sink);
  EXPECT_EQ(sink.result(),
            R"({"boxes":[{"key":"Cart","kind":"class","life":[[0,2]],"parent":-1,"weight":1},)"
            R"({"key":"Line","kind":"class","life":[[1,2]],"parent":-1,"weight":1}],)"
            R"("steps":["r0","r1"],"touched":[[[0,"added"]],[[1,"added"]]]})");
}

}  // namespace
