#include <gtest/gtest.h>

#include "drift/core/layout/Component.hpp"

namespace {

/// The pseudo nodes are below zero and an empty component takes no room (DS-392).
TEST(TestComponent, ItIsEmptyUntilItIsTold) {
  const drift::core::layout::Component v;
  EXPECT_EQ(drift::core::layout::Component::source, -1);
  EXPECT_EQ(drift::core::layout::Component::sink, -2);
  EXPECT_TRUE(v.nodes.empty() && v.edges.empty());
  EXPECT_EQ(v.w + v.h, 0);
}

}  // namespace
