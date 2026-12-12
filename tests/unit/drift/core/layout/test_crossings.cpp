#include <gtest/gtest.h>

#include <cstddef>
#include <map>
#include <vector>

#include "drift/core/layout/Crossings.hpp"
#include "drift/core/layout/Point.hpp"

namespace {

using drift::core::layout::Crossings;
using drift::core::layout::Point;

/// A route across another's upright, strictly inside both, is one crossing for each of them (DS-1101).
TEST(TestCrossings, AFlatSegmentAcrossAnUprightCrossesItOnceForEach) {
  const Crossings c({{0, {{0, 50}, {100, 50}}}, {1, {{40, 0}, {40, 100}}}});
  EXPECT_EQ(c.of(0), 1);
  EXPECT_EQ(c.of(1), 1);
}

/// Segments that only touch, at an end or along a side, do not cross.
TEST(TestCrossings, SegmentsThatOnlyTouchDoNotCross) {
  const Crossings c({{0, {{0, 50}, {100, 50}}},         // flat at y 50 over 0..100
                     {1, {{100, 0}, {100, 100}}},       // upright at its right end
                     {2, {{40, 50}, {40, 100}}},        // upright starting on it
                     {3, {{0, 0}, {0, 50}}}});          // upright ending at its left end
  EXPECT_EQ(c.of(0), 0);
}

/// An edge never crosses itself, and a segment of no length or aslant crosses nothing.
TEST(TestCrossings, AnEdgeIsNotCountedAgainstItselfAndNoSegmentOfNoLengthOrAslantCrosses) {
  const Crossings own({{0, {{0, 50}, {100, 50}, {100, 0}, {40, 0}, {40, 100}}}});  // its last leg runs down across its first
  EXPECT_EQ(own.of(0), 0);
  const Crossings odd({{0, {{0, 50}, {100, 50}}}, {1, {{40, 50}, {40, 50}}}, {2, {{60, 0}, {70, 100}}}});
  EXPECT_EQ(odd.of(0), 0);
}

/// A route that turns crosses every route it meets, each time: here an upright and a flat segment of two others.
TEST(TestCrossings, ARouteCountsEveryCrossingOfEveryOtherRoute) {
  const Crossings c({{0, {{0, 50}, {100, 50}, {100, 150}}},  // across, then down
                     {1, {{50, 0}, {50, 100}}},               // crosses 0's flat segment
                     {2, {{80, 100}, {120, 100}}},            // crosses 0's upright
                     {3, {{20, 0}, {20, 100}, {200, 100}}}});  // crosses 0's flat and 0's upright
  EXPECT_EQ(c.of(0), 4);
  EXPECT_EQ(c.of(3), 2);
}

/// An edge the set has no route of crosses nothing.
TEST(TestCrossings, AnEdgeWithNoRouteCrossesNothing) {
  const Crossings c({{0, {{0, 50}, {100, 50}}}});
  EXPECT_EQ(c.of(7), 0);
}

}  // namespace
