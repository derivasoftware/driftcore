#include <gtest/gtest.h>

#include <limits>
#include <vector>

#include "drift/core/layout/Component.hpp"
#include "drift/core/layout/Layerer.hpp"
#include "drift/core/layout/Rect.hpp"
#include "drift/core/layout/Spacing.hpp"

namespace {

using drift::core::layout::Component;
using drift::core::layout::Layerer;
using drift::core::layout::Rect;
using drift::core::layout::Spacing;

/// Assigns a component's layers (DS-370): longest paths from the sources, a dummy where a long edge crosses a layer.
TEST(TestLayerer, EachNodeGoesBelowItsLongestPathAndALongEdgeGetsADummy) {
  constexpr auto none = std::numeric_limits<std::size_t>::max();
  Component c;
  c.nodes = {0, 1, 2};
  c.edges = {{0, 1, none}, {1, 2, none}, {0, 2, none}};  // 0 above 1 above 2, and 0 above 2 across a layer
  const std::vector<Rect> rel = {{0, 0, 100, 40}, {0, 0, 80, 30}, {0, 0, 60, 20}};
  const auto L = Layerer(Spacing{}).of(c, rel);
  EXPECT_EQ(L.real, 3);
  EXPECT_EQ(L.depth, 2);
  EXPECT_EQ(L.layer[0], 0);
  EXPECT_EQ(L.layer[1], 1);
  EXPECT_EQ(L.layer[2], 2);
  EXPECT_EQ(L.total, 4);  // one dummy, for the edge from 0 to 2
  EXPECT_EQ(L.widths[3], Spacing{}.channel);
  EXPECT_EQ(L.chain.at({0, 2}).size(), 1u);
  EXPECT_EQ(L.rows[1].size(), 2u);  // node 1 and the dummy share the middle layer
}

/// An edge that orders no layer leaves the layers as they are, and crosses the ones between its ends with a dummy each,
/// like a long edge, by its own number (DS-525).
TEST(TestLayerer, AnEdgeThatOrdersNoLayerKeepsTheLayersAndCrossesThemWithDummies) {
  constexpr auto none = std::numeric_limits<std::size_t>::max();
  Component c;
  c.nodes = {0, 1, 2, 3};
  c.edges = {{0, 1, none}, {1, 2, none}};  // 0 above 1 above 2; 3 alone in the top layer
  c.bows = {{2, 0, 7}, {3, 0, 8}};          // 2 with 0 across a layer, and 3 with 0 in one layer: neither orders any
  const std::vector<Rect> rel = {{0, 0, 100, 40}, {0, 0, 80, 30}, {0, 0, 60, 20}, {0, 0, 60, 20}};
  const auto L = Layerer(Spacing{}).of(c, rel);
  EXPECT_EQ(L.layer[0], 0);
  EXPECT_EQ(L.layer[1], 1);
  EXPECT_EQ(L.layer[2], 2);
  EXPECT_EQ(L.layer[3], 0);  // the bow to 0 puts 3 in no lower layer
  ASSERT_EQ(L.bowChain.count(7), 1u);
  EXPECT_EQ(L.bowChain.at(7).size(), 1u);    // one dummy, in the middle layer
  EXPECT_EQ(L.bowChain.count(8), 0u);        // one layer: nothing to cross
  EXPECT_EQ(L.layer[L.bowChain.at(7)[0]], 1);
}

}  // namespace
