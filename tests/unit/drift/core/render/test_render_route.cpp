#include <gtest/gtest.h>

#include <vector>

#include "drift/core/render/Layout.hpp"

namespace {

using drift::core::render::Point;
using drift::core::render::Route;

/// The segment a label is written beside: the longest, or a loop's far side; where a label the router did not place is written, in SVG and in text (DS-863).
class TestRoute : public ::testing::Test {
 protected:
  static bool same(const Point& a, const Point& b) { return a.x == b.x && a.y == b.y; }
};

TEST_F(TestRoute, TheLongestSegmentIsTheOneWithTheMostLength) {
  const std::vector<Point> points{{0, 0}, {0, 10}, {40, 10}, {40, 15}};  // down 10, across 40, down 5
  const auto [a, b] = Route::labelSegment(points, false);
  EXPECT_TRUE(same(a, {0, 10}));
  EXPECT_TRUE(same(b, {40, 10}));
}

TEST_F(TestRoute, OfEqualSegmentsTheFirstIsTaken) {
  const std::vector<Point> points{{0, 0}, {20, 0}, {20, 20}};
  const auto [a, b] = Route::labelSegment(points, false);
  EXPECT_TRUE(same(a, {0, 0}));
  EXPECT_TRUE(same(b, {20, 0}));
}

TEST_F(TestRoute, ARouteOfTwoPointsIsItsOneSegment) {
  const std::vector<Point> points{{5, 7}, {5, 30}};
  const auto [a, b] = Route::labelSegment(points, false);
  EXPECT_TRUE(same(a, {5, 7}));
  EXPECT_TRUE(same(b, {5, 30}));
}

TEST_F(TestRoute, ALoopsLabelGoesBesideItsFarSide) {
  const std::vector<Point> points{{10, 0}, {30, 0}, {30, 4}, {10, 4}};  // out of the box, down its far side, back in
  const auto [a, b] = Route::labelSegment(points, true);
  EXPECT_TRUE(same(a, {30, 0}));
  EXPECT_TRUE(same(b, {30, 4}));
}

}  // namespace
