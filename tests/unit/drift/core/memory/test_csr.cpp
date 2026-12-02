// Csr: a relation's adjacency as plain data, built from a flat table of (from, to) pairs.
// Unit tests per function and per invariant (MEMORY-TEST-CATALOGUE.md: aliasing AL11/AL12, lifetimes L3, exception
// guarantee E4, moves L17), written against w2:p3's design (design/ds/memory.ds, REQ-00550-1..REQ-00554-1) and the
// Owner's decisions of 2026-12-01: a misuse aborts in a checked build; bad input data throws in every build.
#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Csr.hpp"
#include "memory_test_build.hpp"

using drift::core::memory::Column;
using drift::core::memory::Csr;

namespace {

using Lists = std::vector<std::vector<std::uint32_t>>;

class TestCsr : public ::testing::Test {
 protected:
  static Column<std::uint32_t> column(const std::vector<std::uint32_t>& values) {
    Column<std::uint32_t> c;
    c.append(values.data(), values.size());
    return c;
  }
  static Lists lists(std::uint32_t nodes, const std::vector<std::uint32_t>& from, const std::vector<std::uint32_t>& to) {
    Lists l(nodes);
    for (std::size_t i = 0; i < from.size(); ++i) l[from[i]].push_back(to[i]);
    return l;
  }
  static Lists answer(const Csr& csr) {
    Lists l(csr.nodes());
    for (std::uint32_t n = 0; n < csr.nodes(); ++n)
      for (std::uint32_t t : csr.targets(n)) l[n].push_back(t);
    return l;
  }
  static Csr built(std::uint32_t nodes, const std::vector<std::uint32_t>& from, const std::vector<std::uint32_t>& to) {
    Csr csr;
    csr.build(nodes, column(from), column(to));
    return csr;
  }
};

// ---- build and targets (REQ-00550-1)

TEST_F(TestCsr, EachNodesTargetsAreListedInTheOrderTheirPairsWereGiven) {
  const std::vector<std::uint32_t> from = {3, 0, 3, 1, 0, 3, 2};
  const std::vector<std::uint32_t> to = {9, 8, 7, 6, 5, 4, 3};
  const Csr csr = built(4, from, to);
  EXPECT_EQ(answer(csr), lists(4, from, to));
  EXPECT_EQ(csr.nodes(), 4u);
  EXPECT_EQ(csr.edges(), 7u);
}

TEST_F(TestCsr, TheReverseIsTheSameBuildWithTheColumnsSwapped) {
  const std::vector<std::uint32_t> from = {0, 0, 1, 2, 2, 2};
  const std::vector<std::uint32_t> to = {2, 1, 2, 0, 1, 1};
  const Csr reverse = built(3, to, from);
  EXPECT_EQ(answer(reverse), lists(3, to, from));
}

TEST_F(TestCsr, NodesWithNoTargetsAtTheStartInTheMiddleAndAtTheEndAreEmpty) {
  const std::vector<std::uint32_t> from = {1, 1, 3};
  const std::vector<std::uint32_t> to = {0, 4, 2};
  const Csr csr = built(5, from, to);
  EXPECT_TRUE(csr.targets(0).empty());
  EXPECT_EQ(csr.targets(1).size(), 2u);
  EXPECT_TRUE(csr.targets(2).empty());
  EXPECT_EQ(csr.targets(3).size(), 1u);
  EXPECT_TRUE(csr.targets(4).empty());
}

TEST_F(TestCsr, SelfLoopsAndRepeatedPairsAreKept) {
  const std::vector<std::uint32_t> from = {2, 2, 2, 0};
  const std::vector<std::uint32_t> to = {2, 2, 1, 0};
  EXPECT_EQ(answer(built(3, from, to)), lists(3, from, to));
}

TEST_F(TestCsr, ABuildOverNoNodesHasNoNodesAndNoEdges) {
  const Csr csr = built(0, {}, {});
  EXPECT_EQ(csr.nodes(), 0u);
  EXPECT_EQ(csr.edges(), 0u);
}

TEST_F(TestCsr, ABuildOverNodesWithoutPairsHasEveryNodeEmpty) {
  const Csr csr = built(100, {}, {});
  EXPECT_EQ(csr.nodes(), 100u);
  for (std::uint32_t n = 0; n < 100; ++n) EXPECT_TRUE(csr.targets(n).empty());
}

TEST_F(TestCsr, ANewCsrHasNoNodes) {
  const Csr csr;
  EXPECT_EQ(csr.nodes(), 0u);
  EXPECT_EQ(csr.edges(), 0u);
}

TEST_F(TestCsr, TheTargetsOfConsecutiveNodesAreConsecutiveRangesOfOneBlock) {
  const Csr csr = built(4, {0, 1, 1, 3, 3, 3}, {1, 2, 3, 4, 5, 6});
  for (std::uint32_t n = 0; n + 1 < csr.nodes(); ++n) EXPECT_EQ(csr.targets(n).end(), csr.targets(n + 1).begin());
  EXPECT_EQ(csr.targets(3).end() - csr.targets(0).begin(), 6);
}

TEST_F(TestCsr, OneColumnMayBeBothEnds) {  // AL11
  const Column<std::uint32_t> ends = column({0, 1, 1, 2});
  Csr csr;
  csr.build(3, ends, ends);
  EXPECT_EQ(answer(csr), (Lists{{0}, {1, 1}, {2}}));
}

// ---- rebuild and reset (REQ-00552-1)

TEST_F(TestCsr, ARebuildReplacesTheLastAndGrowsNothingForTheSameSize) {
  Csr csr;
  csr.build(50, column(std::vector<std::uint32_t>(400, 7)), column(std::vector<std::uint32_t>(400, 1)));
  const std::size_t relocations = csr.relocations();
  std::vector<std::uint32_t> from, to;
  for (std::uint32_t i = 0; i < 400; ++i) {
    from.push_back(i % 50);
    to.push_back(i);
  }
  csr.build(50, column(from), column(to));
  EXPECT_EQ(answer(csr), lists(50, from, to));
  EXPECT_EQ(csr.relocations(), relocations);
  csr.build(10, column({1, 2}), column({3, 4}));  // smaller: nothing grows either
  EXPECT_EQ(csr.nodes(), 10u);
  EXPECT_EQ(csr.edges(), 2u);
  EXPECT_EQ(csr.relocations(), relocations);
}

TEST_F(TestCsr, AResetLeavesNoNodesAndTheNextBuildGrowsNothing) {
  Csr csr;
  csr.build(20, column(std::vector<std::uint32_t>(100, 3)), column(std::vector<std::uint32_t>(100, 4)));
  const std::size_t relocations = csr.relocations();
  csr.reset();
  EXPECT_EQ(csr.nodes(), 0u);
  EXPECT_EQ(csr.edges(), 0u);
  csr.build(20, column(std::vector<std::uint32_t>(100, 5)), column(std::vector<std::uint32_t>(100, 6)));
  EXPECT_EQ(csr.targets(5).size(), 100u);
  EXPECT_EQ(csr.relocations(), relocations);
}

// ---- refused input: thrown in every build, the last build intact (REQ-00551-1, CST-00050-1)

TEST_F(TestCsr, APairPastTheNodesIsRefusedAndTheLastBuildStays) {
  Csr csr = built(3, {0, 2}, {1, 1});
  const Lists before = answer(csr);
  for (std::uint32_t bad : {3u, 4u, 0xFFFFFFFFu}) {
    EXPECT_THROW(csr.build(3, column({0, 1, bad, 2}), column({0, 0, 0, 0})), std::invalid_argument);
    EXPECT_EQ(answer(csr), before);
    EXPECT_EQ(csr.nodes(), 3u);
    EXPECT_EQ(csr.edges(), 2u);
  }
}

TEST_F(TestCsr, ColumnsOfTwoLengthsAreRefusedAndTheLastBuildStays) {
  Csr csr = built(3, {0, 2}, {1, 1});
  const Lists before = answer(csr);
  EXPECT_THROW(csr.build(3, column({0, 1}), column({0})), std::invalid_argument);
  EXPECT_THROW(csr.build(3, column({}), column({0})), std::invalid_argument);
  EXPECT_EQ(answer(csr), before);
}

TEST_F(TestCsr, ARefusedFirstBuildLeavesANewCsr) {
  Csr csr;
  EXPECT_THROW(csr.build(1, column({1}), column({0})), std::invalid_argument);
  EXPECT_EQ(csr.nodes(), 0u);
  EXPECT_EQ(csr.edges(), 0u);
}

// ---- lifetimes: a range is a view until the next build or reset (L3; the design's table)

TEST_F(TestCsr, ATargetsRangeSurvivesReadsOfOtherNodes) {
  const Csr csr = built(3, {0, 1, 1}, {5, 6, 7});
  const auto range = csr.targets(1);
  for (std::uint32_t n = 0; n < 3; ++n) static_cast<void>(csr.targets(n));
  EXPECT_EQ(std::vector<std::uint32_t>(range.begin(), range.end()), (std::vector<std::uint32_t>{6, 7}));
}

TEST_F(TestCsr, ATargetsRangeDiesWhenALargerBuildMovesTheBlock) {
  DRIFT_EXPECT_USE_AFTER_FREE({
    Csr csr(1, 1);
    csr.build(2, column({0, 1}), column({1, 0}));
    const auto range = csr.targets(0);
    csr.build(2, column(std::vector<std::uint32_t>(5000, 0)), column(std::vector<std::uint32_t>(5000, 1)));
    volatile std::uint32_t read = *range.begin();
    static_cast<void>(read);
  });
}

// ---- copies and moves (CST-00052-1)

TEST_F(TestCsr, ACopyIsACsrOfItsOwn) {
  Csr source = built(2, {0, 1}, {1, 0});
  Csr copy = source;
  source.build(2, column({1}), column({1}));
  EXPECT_EQ(answer(copy), (Lists{{1}, {0}}));
  EXPECT_EQ(answer(source), (Lists{{}, {1}}));
}

TEST_F(TestCsr, AMovedCsrKeepsItsRelationAndTheSourceIsEmptyAndUsable) {
  Csr source = built(3, {0, 2, 2}, {1, 0, 1});
  Csr target(std::move(source));
  EXPECT_EQ(answer(target), (Lists{{1}, {}, {0, 1}}));
  EXPECT_EQ(source.nodes(), 0u);  // NOLINT(bugprone-use-after-move): the moved-from state is what is tested
  EXPECT_EQ(source.edges(), 0u);
  source.build(2, column({1}), column({0}));
  EXPECT_EQ(answer(source), (Lists{{}, {0}}));
  Csr assigned = built(1, {0}, {0});
  assigned = std::move(target);
  EXPECT_EQ(assigned.nodes(), 3u);
  EXPECT_EQ(target.nodes(), 0u);  // NOLINT(bugprone-use-after-move)
}

// ---- misuse: refused in a checked build (REQ-00553-1, CST-00057-1; D1/D2)

TEST_F(TestCsr, ANodePastTheNodesIsRefused) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Csr csr;
    csr.build(3, Column<std::uint32_t>(), Column<std::uint32_t>());
    volatile std::uint32_t n = csr.targets(3).size();
    static_cast<void>(n);
  });
}

TEST_F(TestCsr, ANodeOfANewCsrIsRefused) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    const Csr csr;
    volatile std::uint32_t n = csr.targets(0).size();
    static_cast<void>(n);
  });
}

}  // namespace
