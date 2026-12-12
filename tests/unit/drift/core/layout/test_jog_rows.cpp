#include <gtest/gtest.h>

#include <utility>
#include <vector>

#include "drift/core/layout/JogRows.hpp"

namespace {

using drift::core::layout::JogRows;
using drift::core::layout::JogRun;

/// The rows the jogs of one gap take (DS-352, REQ-01500-1): jogs that do not overlap share a row.
class TestJogRows : public ::testing::Test {
 protected:
  static constexpr int kAir = 2;
};

TEST_F(TestJogRows, JogsThatDoNotOverlapShareARowAndOverlappingOnesDoNot) {
  // [0,10] and [12,20] leave two columns between them; [5,15] overlaps both
  const std::vector<int> row = JogRows::pack({{0, 10}, {12, 20}, {5, 15}}, kAir);
  EXPECT_EQ(row[0], row[1]);
  EXPECT_NE(row[2], row[0]);
  EXPECT_EQ(JogRows::count({{0, 10}, {12, 20}, {5, 15}}, kAir), 2);
}

TEST_F(TestJogRows, TwoJogsCloserThanTheAirTakeTwoRows) {
  EXPECT_EQ(JogRows::count({{0, 10}, {11, 20}}, kAir), 2);  // one column apart: no blank between them
  EXPECT_EQ(JogRows::count({{0, 10}, {12, 20}}, kAir), 1);
  EXPECT_EQ(JogRows::count({}, kAir), 0);
}

TEST_F(TestJogRows, TheAirIsALaneAndAtLeastTwoColumns) {
  EXPECT_EQ(JogRows::air(1), 2);
  EXPECT_EQ(JogRows::air(12), 12);
}

TEST_F(TestJogRows, JogsHeadingRightGoHigherTheFurtherRightTheyStartSoTheirLegsDoNotCross) {
  // two overlapping jogs heading right: the one starting at 5 above the one starting at 0
  const std::vector<int> row = JogRows::directed({{0, 10, 0, 10}, {5, 15, 5, 15}}, kAir);
  EXPECT_LT(row[1], row[0]);
}

TEST_F(TestJogRows, JogsHeadingLeftGoHigherTheFurtherLeftTheyStart) {
  const std::vector<int> row = JogRows::directed({{10, 0, 0, 10}, {15, 5, 5, 15}}, kAir);
  EXPECT_LT(row[0], row[1]);
}

TEST_F(TestJogRows, JogsHeadingLeftAreAboveThoseHeadingRightAndEachDirectionSharesItsRows) {
  // left: [0,10] and [12,20] share; right: [3,8] and [30,40] share
  const std::vector<int> row = JogRows::directed({{10, 0, 0, 10}, {20, 12, 12, 20}, {3, 8, 3, 8}, {30, 40, 30, 40}}, kAir);
  EXPECT_EQ(row[0], row[1]);
  EXPECT_EQ(row[2], row[3]);
  EXPECT_LT(row[0], row[2]);
  EXPECT_EQ(JogRows::countDirected({{10, 0, 0, 10}, {20, 12, 12, 20}, {3, 8, 3, 8}, {30, 40, 30, 40}}, kAir), 2);
}

TEST_F(TestJogRows, NoTwoJogsOnARowOverlapEitherWay) {
  // a dense band: every pair on one row keeps the air between them, in both packings
  std::vector<JogRun> runs;
  std::vector<std::pair<int, int>> spans;
  for (int i = 0; i < 40; ++i) {
    const int a = (i * 37) % 200, b = a + 5 + (i * 13) % 60;
    runs.push_back(i % 2 ? JogRun{a, b, a, b} : JogRun{b, a, a, b});
    spans.emplace_back(a, b);
  }
  for (const std::vector<int>& row : {JogRows::directed(runs, kAir), JogRows::pack(spans, kAir)})
    for (std::size_t i = 0; i < spans.size(); ++i)
      for (std::size_t k = i + 1; k < spans.size(); ++k)
        if (row[i] == row[k])
          EXPECT_TRUE(spans[i].second + kAir <= spans[k].first || spans[k].second + kAir <= spans[i].first) << i << " " << k;
}

}  // namespace
