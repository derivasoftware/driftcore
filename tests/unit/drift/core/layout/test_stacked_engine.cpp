#include <gtest/gtest.h>

#include "drift/core/layout/SequenceSpacing.hpp"
#include "drift/core/layout/StackedEngine.hpp"

namespace {

drift::core::layout::StackedEngine svgEngine() { return drift::core::layout::StackedEngine(drift::core::layout::SequenceSpacing::of(8, 18, 7)); }

/// Two lanes are as far apart as their heads need; a label wider than the gap they leave pushes them apart.
TEST(TestStackedEngine, ALabelThatDoesNotFitPushesTheLanesApart) {
  drift::core::layout::SequenceGraph g;
  g.lanes = {{4, false}, {4, false}};
  g.messages = {{0, 1, 2, 0}};
  const drift::core::layout::SequencePlacement narrow = svgEngine().place(g);
  ASSERT_EQ(narrow.lanes.size(), 2u);
  const int gapNarrow = narrow.lanes[1].centre - narrow.lanes[0].centre;
  EXPECT_EQ(gapNarrow, 26 + 26 + 24);  // half of each 52 px head and the gap between heads
  g.messages[0].labelLength = 30;
  const drift::core::layout::SequencePlacement wide = svgEngine().place(g);
  EXPECT_EQ(wide.lanes[1].centre - wide.lanes[0].centre, 30 * 8 + 32);  // the label and its room
  ASSERT_EQ(wide.rows.size(), 1u);
  EXPECT_LT(wide.rows[0].top, wide.rows[0].line);
}

/// A label crossing two gaps spreads what it lacks over both, the rest on the last.
TEST(TestStackedEngine, WhatALabelLacksIsSpreadOverTheGapsItCrosses) {
  drift::core::layout::SequenceGraph g;
  g.lanes = {{4, false}, {4, false}, {4, false}};
  g.messages = {{0, 2, 40, 0}};
  const drift::core::layout::SequencePlacement p = svgEngine().place(g);
  const int first = p.lanes[1].centre - p.lanes[0].centre, second = p.lanes[2].centre - p.lanes[1].centre;
  EXPECT_EQ(first + second, 40 * 8 + 32);
  EXPECT_LE(second - first, 1);
}

/// A message to its own lane is taller than one between two, and a frame wraps its rows with its else inside.
TEST(TestStackedEngine, ASelfMessageIsTallerAndAFrameWrapsItsRowsAndItsElse) {
  drift::core::layout::SequenceGraph g;
  g.lanes = {{4, false}, {4, false}};
  g.messages = {{0, 1, 3, 0}, {1, 1, 3, 1}};
  g.blocks = {{0, 1, 3, 5, {1}}};
  const drift::core::layout::SequencePlacement p = svgEngine().place(g);
  ASSERT_EQ(p.rows.size(), 2u);
  EXPECT_GT(p.rows[1].bottom - p.rows[1].top, p.rows[0].bottom - p.rows[0].top);
  ASSERT_EQ(p.blocks.size(), 1u);
  EXPECT_LT(p.blocks[0].top, p.rows[0].line);
  EXPECT_GT(p.blocks[0].bottom, p.rows[1].line);
  EXPECT_LT(p.blocks[0].left, p.lanes[0].centre);
  ASSERT_EQ(p.blocks[0].dividers.size(), 1u);
  EXPECT_LT(p.blocks[0].dividers[0].y, p.rows[1].line);
  EXPECT_GE(p.width, p.blocks[0].right);
  EXPECT_GT(p.height, p.rows[1].bottom);
}

/// An else whose branch starts with a nested frame is drawn above that frame's header, in its own frame (DS-692): the
/// outer frame's divider and the inner frame's header share a row, and the divider comes first.
TEST(TestStackedEngine, AnElseIsDrawnAboveAFrameItsBranchStartsWith) {
  drift::core::layout::SequenceGraph g;
  g.lanes = {{4, false}, {4, false}};
  g.messages = {{0, 1, 3, 0}, {0, 1, 3, 1}, {0, 1, 3, 2}};
  g.blocks = {{0, 2, 3, 5, {1}}, {1, 2, 3, 5, {2}}};  // the outer else at row 1, where the inner frame opens
  const drift::core::layout::SequencePlacement p = svgEngine().place(g);
  ASSERT_EQ(p.blocks.size(), 2u);
  ASSERT_EQ(p.blocks[0].dividers.size(), 1u);
  ASSERT_EQ(p.blocks[1].dividers.size(), 1u);
  EXPECT_LT(p.blocks[0].dividers[0].y, p.blocks[1].top);         // the outer else above the inner frame
  EXPECT_GT(p.blocks[1].dividers[0].y, p.blocks[1].top);         // the inner else inside it
  EXPECT_LT(p.blocks[1].dividers[0].y, p.rows[2].line);
}

/// A divider's label is written inside its frame: a frame whose longest else says more than its own label is as wide as that.
TEST(TestStackedEngine, AFrameHoldsItsLongestElse) {
  drift::core::layout::SequenceGraph g;
  g.lanes = {{4, false}, {4, false}};
  g.messages = {{0, 1, 3, 0}, {0, 1, 3, 1}};
  g.blocks = {{0, 1, 3, 5, {1}, 4}};
  const int narrow = svgEngine().place(g).blocks[0].right;
  g.blocks[0].dividerLength = 200;
  const drift::core::layout::SequencePlacement p = svgEngine().place(g);
  EXPECT_GT(p.blocks[0].right, narrow);
  EXPECT_GT(p.blocks[0].right - p.blocks[0].left, 200);
  EXPECT_GE(p.width, p.blocks[0].right);
}

/// An empty first branch: the else at the frame's own first row is drawn under its header.
TEST(TestStackedEngine, AnElseAtTheFramesFirstRowIsDrawnUnderItsHeader) {
  drift::core::layout::SequenceGraph g;
  g.lanes = {{4, false}, {4, false}};
  g.messages = {{0, 1, 3, 0}};
  g.blocks = {{0, 0, 3, 5, {0}}};
  const drift::core::layout::SequencePlacement p = svgEngine().place(g);
  ASSERT_EQ(p.blocks[0].dividers.size(), 1u);
  EXPECT_GT(p.blocks[0].dividers[0].y, p.blocks[0].top);
  EXPECT_LT(p.blocks[0].dividers[0].y, p.rows[0].line);
}

/// Two frames over the same rows, the second listed nested in the first's else (an alt whose else is all one alt):
/// the second is inset inside the first, and the first's else is drawn above the second's header (DS-692).
TEST(TestStackedEngine, AFrameOverTheSameRowsListedAfterAnotherIsNestedInIt) {
  drift::core::layout::SequenceGraph g;
  g.lanes = {{4, false}, {4, false}};
  g.messages = {{0, 1, 3, 0}, {0, 1, 3, 1}};
  g.blocks = {{0, 1, 3, 5, {0}}, {0, 1, 3, 5, {1}}};  // the outer's first branch empty, its else the inner alt
  const drift::core::layout::SequencePlacement p = svgEngine().place(g);
  ASSERT_EQ(p.blocks.size(), 2u);
  EXPECT_GT(p.blocks[1].left, p.blocks[0].left);                 // inset: nested
  EXPECT_LT(p.blocks[0].dividers[0].y, p.blocks[1].top);         // the outer else above the inner frame
}

/// No lane, nothing placed.
TEST(TestStackedEngine, NoLanePlacesNothing) {
  const drift::core::layout::SequencePlacement p = svgEngine().place(drift::core::layout::SequenceGraph());
  EXPECT_TRUE(p.lanes.empty());
  EXPECT_EQ(p.width, 0);
}

/// The last lane's message to itself has room for its whole label, as any other lane's has (DIA-16, DS-849).
TEST(TestStackedEngine, TheLastLanesSelfMessageFitsInTheWidth) {
  drift::core::layout::SequenceGraph g;
  g.lanes = {{4, false}, {4, false}};
  g.messages = {{0, 1, 3, 0}, {1, 1, 40, 1}};
  const drift::core::layout::SequencePlacement p = svgEngine().place(g);
  EXPECT_GE(p.width, p.lanes[1].centre + p.selfWidth + 40 * 8);
}

/// A closed frame stands on a row of its own (DS-1024, REQ-01326-1): a header and a body between the rows round it,
/// from the leftmost to the rightmost lane it names and no wider than they need, a lane between them included.
TEST(TestStackedEngine, AClosedFrameStandsOnItsOwnRowOverTheLanesItNames) {
  drift::core::layout::SequenceGraph g;
  g.lanes = {{4, false}, {4, false}, {4, false}, {4, false}};
  g.messages = {{0, 1, 3, 0}, {1, 3, 3, 2}};
  drift::core::layout::SequenceBlock ref{1, 1, 3, 5, {}, 0};
  ref.over = {2, 1};
  g.blocks = {ref};
  const drift::core::layout::SequencePlacement p = svgEngine().place(g);
  ASSERT_EQ(p.rows.size(), 3u);
  ASSERT_EQ(p.blocks.size(), 1u);
  EXPECT_LE(p.rows[0].bottom, p.rows[1].top);
  EXPECT_LE(p.rows[1].top, p.blocks[0].top);
  EXPECT_LT(p.blocks[0].top, p.rows[1].line);  // its header, then its body
  EXPECT_LT(p.rows[1].line, p.blocks[0].bottom);
  EXPECT_LE(p.blocks[0].bottom, p.rows[1].bottom);
  EXPECT_LE(p.rows[1].bottom, p.rows[2].top);
  EXPECT_LT(p.blocks[0].left, p.lanes[1].centre);
  EXPECT_GT(p.blocks[0].left, p.lanes[0].centre);
  EXPECT_GT(p.blocks[0].right, p.lanes[2].centre);
  EXPECT_LT(p.blocks[0].right, p.lanes[3].centre);
}

/// A frame round a closed frame holds it (DS-1024): an alt that holds nothing else spans the lanes the closed frame
/// stands over, round it, and an else may come right after it.
TEST(TestStackedEngine, AFrameRoundAClosedFrameHoldsIt) {
  drift::core::layout::SequenceGraph g;
  g.lanes = {{4, false}, {4, false}, {4, false}};
  g.messages = {{2, 0, 3, 1}};
  drift::core::layout::SequenceBlock alt{0, 1, 3, 3, {1}, 4};
  drift::core::layout::SequenceBlock ref{0, 0, 3, 5, {}, 0};
  ref.over = {1, 2};
  g.blocks = {alt, ref};
  const drift::core::layout::SequencePlacement p = svgEngine().place(g);
  ASSERT_EQ(p.blocks.size(), 2u);
  EXPECT_LT(p.blocks[0].top, p.blocks[1].top);
  EXPECT_LT(p.blocks[0].left, p.blocks[1].left);
  EXPECT_GT(p.blocks[0].right, p.blocks[1].right);
  ASSERT_EQ(p.blocks[0].dividers.size(), 1u);
  EXPECT_GT(p.blocks[0].dividers[0].y, p.blocks[1].bottom);
  EXPECT_LT(p.blocks[0].dividers[0].y, p.rows[1].line);
}

}  // namespace
