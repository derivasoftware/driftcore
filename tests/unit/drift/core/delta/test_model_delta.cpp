#include <gtest/gtest.h>

#include "drift/core/delta/ModelDelta.hpp"
#include "drift/core/emit/JsonSink.hpp"

namespace {

using drift::core::delta::ModelDelta;

/// A delta of moves alone is unchanged; any entity, relation or finding added or removed is a change (REQ-01406-2).
TEST(TestModelDelta, MovesAloneLeaveItUnchanged) {
  ModelDelta delta;
  EXPECT_TRUE(delta.unchanged());
  delta.moved = {"A"};
  EXPECT_TRUE(delta.unchanged());
  delta.removed = {"B"};
  EXPECT_FALSE(delta.unchanged());
}

/// An empty delta is written as its record with every list empty (REQ-01407-2).
TEST(TestModelDelta, AnEmptyDeltaIsWrittenWithEveryListEmpty) {
  drift::core::emit::JsonSink sink(false);
  ModelDelta().emit(sink);
  sink.described("model delta");
  EXPECT_EQ(sink.result(),
            "{\"entities\":{\"added\":[],\"changed\":[],\"moved\":[],\"removed\":[]},\"findings\":{\"added\":[],\"changed\":[],"
            "\"removed\":[]},"
            "\"relations\":{\"added\":[],\"removed\":[]}}");
}

}  // namespace
