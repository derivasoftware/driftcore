#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/render/LabelSpot.hpp"

namespace {

using drift::core::render::LabelMetrics;
using drift::core::render::LabelPlace;
using drift::core::render::LabelSpot;
using drift::core::render::Point;
using drift::core::render::Rect;

/// Cells: one character a cell, one line a row, two cells from an upright line.
LabelSpot cells() {
  LabelMetrics m;
  m.gap = 2;
  return LabelSpot(m);
}

const std::vector<Point> kUpright{Point{10, 0}, Point{10, 20}};
const std::vector<std::string> kLabel{"uses"};

/// The search keeps the drawing's own first spot when nothing is in the way (DS-868), so such a drawing stays the same.
TEST(TestLabelSpot, KeepsTheFirstSpotWhenItIsClear) {
  const LabelPlace first{Point{12, 10}, false};
  const LabelPlace got = cells().find(first, kUpright, kLabel, {}, {});
  EXPECT_EQ(got.at.x, 12);
  EXPECT_EQ(got.at.y, 10);
}

/// A box over the first spot moves the label to the next clear one, which its text does not cover.
TEST(TestLabelSpot, MovesOffABoxToTheNextClearSpot) {
  const LabelSpot spot = cells();
  const std::vector<Rect> boxes{Rect{11, 8, 8, 4}};
  const LabelPlace got = spot.find({Point{12, 10}, false}, kUpright, kLabel, boxes, {});
  const Rect covers = spot.boxOf(got, kLabel);
  EXPECT_FALSE(covers.x < 19 && 11 < covers.x + covers.w && covers.y < 12 && 8 < covers.y + covers.h);
  EXPECT_FALSE(got.at.x == 12 && got.at.y == 10);
}

/// A label placed before counts as taken, as a box does; and when no spot is clear the first spot is kept.
TEST(TestLabelSpot, CountsLabelsPlacedBeforeAndKeepsTheFirstWhenNothingIsClear) {
  const LabelSpot spot = cells();
  const LabelPlace first{Point{12, 10}, false};
  const LabelPlace moved = spot.find(first, kUpright, kLabel, {}, {spot.boxOf(first, kLabel)});
  EXPECT_FALSE(moved.at.x == 12 && moved.at.y == 10);
  const std::vector<Rect> everything{Rect{-100, -100, 300, 300}};
  const LabelPlace kept = spot.find(first, kUpright, kLabel, everything, {});
  EXPECT_EQ(kept.at.x, 12);
  EXPECT_EQ(kept.at.y, 10);
}

/// A label's width counts characters, not bytes (DS-868): "⟳" is one cell.
TEST(TestLabelSpot, MeasuresALabelInCharacters) {
  const Rect box = cells().boxOf({Point{0, 0}, false}, {"a \xE2\x9F\xB3"});
  EXPECT_EQ(box.w, 3);
}

}  // namespace
