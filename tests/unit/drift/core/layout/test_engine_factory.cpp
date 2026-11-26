#include <gtest/gtest.h>

#include "drift/core/layout/EngineFactory.hpp"
#include "drift/core/layout/Frame.hpp"
#include "drift/core/layout/Graph.hpp"
#include "drift/core/layout/GridEngine.hpp"
#include "drift/core/layout/PackingEngine.hpp"
#include "drift/core/layout/SequenceSpacing.hpp"
#include "drift/core/layout/StackedEngine.hpp"
#include "drift/core/layout/TableSpacing.hpp"

namespace {

/// The one place that names the layout's engines (DS-392): whoever places is handed an IEngine.
TEST(TestEngineFactory, ThePackingEngineIsHandedOutAsAnEngine) {
  const auto engine = drift::core::layout::EngineFactory::packing();
  ASSERT_NE(engine, nullptr);
  EXPECT_NE(dynamic_cast<const drift::core::layout::PackingEngine*>(engine.get()), nullptr);
  drift::core::layout::Frame unit;
  unit.id = "u";
  unit.w = 120;
  unit.h = 40;
  drift::core::layout::Graph graph;
  graph.root = &unit;
  EXPECT_DOUBLE_EQ(engine->place(graph).boxes.at(0).w, 120);  // the root is the first box read
}

/// A sequence is placed by the stacked engine, handed out as a sequence engine (DS-464).
TEST(TestEngineFactory, TheStackedEngineIsHandedOutAsASequenceEngine) {
  const auto engine = drift::core::layout::EngineFactory::sequence(drift::core::layout::SequenceSpacing::of(8, 18, 7));
  ASSERT_NE(engine, nullptr);
  EXPECT_NE(dynamic_cast<const drift::core::layout::StackedEngine*>(engine.get()), nullptr);
  EXPECT_TRUE(engine->place(drift::core::layout::SequenceGraph()).lanes.empty());
}

/// A table is placed by the grid engine, handed out as a table engine (DS-464).
TEST(TestEngineFactory, TheGridEngineIsHandedOutAsATableEngine) {
  const auto engine = drift::core::layout::EngineFactory::table(drift::core::layout::TableSpacing::of(8, 18));
  ASSERT_NE(engine, nullptr);
  EXPECT_NE(dynamic_cast<const drift::core::layout::GridEngine*>(engine.get()), nullptr);
}

}  // namespace
