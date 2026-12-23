// Csr in the uses it is for: a rule engine's joins walk a relation and its inverse by node, rebuilt on each reload.
// One test per verification of design/ds/memory.ds (the Csr requirements); titles cite MEMORY-TEST-CATALOGUE.md.
#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <vector>

#include "../../../../unit/drift/core/memory/memory_test_build.hpp"
#include "../../../../unit/drift/core/memory/memory_test_seam.hpp"
#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Csr.hpp"
#include "drift/core/memory/LimitExceeded.hpp"

using drift::core::memory::Column;
using drift::core::memory::Csr;
using drift::core::memory::LimitExceeded;
using drift::core::memory::testing::Seam;

namespace {

using Lists = std::vector<std::vector<std::uint32_t>>;

Column<std::uint32_t> column(const std::vector<std::uint32_t>& values) {
  Column<std::uint32_t> c;
  c.append(values.data(), values.size());
  return c;
}

Lists naive(std::uint32_t nodes, const std::vector<std::uint32_t>& from, const std::vector<std::uint32_t>& to) {
  Lists l(nodes);
  for (std::size_t i = 0; i < from.size(); ++i) l[from[i]].push_back(to[i]);
  return l;
}

Lists answer(const Csr& csr) {
  Lists l(csr.nodes());
  for (std::uint32_t n = 0; n < csr.nodes(); ++n)
    for (std::uint32_t t : csr.targets(n)) l[n].push_back(t);
  return l;
}

}  // namespace

// @verifies VER-00608-1
TEST(TestCsrRuns, EachNodesTargetsAreListedInTheOrderGivenForwardAndReverse) {
  // scrambled pairs over 6 nodes: node 0 and 5 have none, a self loop, a repeated pair (catalogue AL11, AL12)
  const std::vector<std::uint32_t> from = {3, 1, 4, 3, 2, 1, 3, 4, 2};
  const std::vector<std::uint32_t> to = {1, 4, 4, 2, 3, 4, 0, 1, 2};
  const Column<std::uint32_t> f = column(from), t = column(to);
  Csr forward, reverse;
  forward.build(6, f, t);
  reverse.build(6, t, f);  // the inverse relation: the same pairs, the columns swapped
  EXPECT_EQ(answer(forward), naive(6, from, to));
  EXPECT_EQ(answer(reverse), naive(6, to, from));
  EXPECT_TRUE(forward.targets(0).empty());
  EXPECT_TRUE(forward.targets(5).empty());
  EXPECT_EQ(answer(forward)[1], (std::vector<std::uint32_t>{4, 4}));  // the repeated pair, twice
  Csr loops;
  loops.build(6, f, f);  // one column as both ends: every pair a self loop
  for (std::uint32_t n = 0; n < 6; ++n)
    for (std::uint32_t target : loops.targets(n)) EXPECT_EQ(target, n);
  EXPECT_EQ(loops.edges(), from.size());
}

// @verifies VER-00609-1
TEST(TestCsrRuns, ABadPairOrTwoLengthsThrowAndLeaveTheLastBuild) {
  Csr csr;
  csr.build(3, column({0, 2, 2}), column({1, 0, 1}));
  const Lists first = answer(csr);
  for (std::uint32_t bad : {3u, 4u, 0xFFFFFFFFu}) {  // a pair from past the nodes, last after good ones
    EXPECT_THROW(csr.build(3, column({0, 1, bad}), column({0, 0, 0})), std::invalid_argument);
    EXPECT_EQ(answer(csr), first);
  }
  EXPECT_THROW(csr.build(3, column({0, 1}), column({0})), std::invalid_argument);  // two lengths
  EXPECT_THROW(csr.build(3, column({}), column({0})), std::invalid_argument);
  EXPECT_EQ(answer(csr), first);
  EXPECT_EQ(csr.nodes(), 3u);
  EXPECT_EQ(csr.edges(), 3u);
  Csr fresh;
  EXPECT_THROW(fresh.build(1, column({1}), column({0})), std::invalid_argument);  // a refused first build
  EXPECT_EQ(fresh.nodes(), 0u);
}

// @verifies VER-00610-1
TEST(TestCsrRuns, NodesPastTheLimitThrowLimitExceeded) {
  DRIFT_REQUIRE_SEAM();
  Seam seam;
  seam.lowerReach("Csr", 10);  // the node limit, lowered (catalogue LM10)
  Csr csr;
  csr.build(10, column({9, 0}), column({0, 9}));  // at the limit
  EXPECT_EQ(csr.nodes(), 10u);
  const Lists before = answer(csr);
  try {
    csr.build(11, column({}), column({}));
    ADD_FAILURE() << "a build past the node limit went through";
  } catch (const LimitExceeded& e) {
    EXPECT_EQ(e.type(), "Csr");
    EXPECT_EQ(e.limit(), 10u);
    EXPECT_EQ(e.requested(), 11u);
  }
  EXPECT_EQ(answer(csr), before);
}

// @verifies VER-00611-1
TEST(TestCsrRuns, ARebuildGrowsNothingForTheSameSize) {
  Csr csr;
  std::vector<std::uint32_t> from, to;
  for (std::uint32_t i = 0; i < 400; ++i) {
    from.push_back(i * 7 % 50);
    to.push_back(i);
  }
  csr.build(50, column(from), column(to));
  const std::size_t relocations = csr.relocations();
  for (std::uint32_t round = 1; round < 5; ++round) {  // each reload: another relation of the same size
    for (std::uint32_t i = 0; i < 400; ++i) from[i] = (i * 13 + round) % 50;
    csr.build(50, column(from), column(to));
    EXPECT_EQ(answer(csr), naive(50, from, to));
    EXPECT_EQ(csr.relocations(), relocations);
  }
  csr.build(10, column({1, 2}), column({3, 4}));  // smaller: nothing grows either
  EXPECT_EQ(csr.relocations(), relocations);
}

// @verifies VER-00612-1
TEST(TestCsrRuns, ANodePastTheNodesStopsInACheckedBuild) {
  DRIFT_EXPECT_MISUSE_ABORTS({
    Csr csr;
    csr.build(3, Column<std::uint32_t>(), Column<std::uint32_t>());
    volatile std::uint32_t n = csr.targets(3).size();
    static_cast<void>(n);
  });
  DRIFT_EXPECT_MISUSE_ABORTS({
    const Csr empty;  // no nodes at all
    volatile std::uint32_t n = empty.targets(0).size();
    static_cast<void>(n);
  });
}

// @verifies VER-00613-1
TEST(TestCsrRuns, TheCountsFollowEveryBuild) {
  Csr csr(4, 16);
  EXPECT_EQ(csr.nodes(), 0u);
  EXPECT_EQ(csr.edges(), 0u);
  csr.build(5, column({0, 1, 1, 4}), column({1, 2, 3, 0}));
  EXPECT_EQ(csr.nodes(), 5u);
  EXPECT_EQ(csr.edges(), 4u);
  csr.build(2, column({1}), column({1}));
  EXPECT_EQ(csr.nodes(), 2u);
  EXPECT_EQ(csr.edges(), 1u);
  csr.build(7, column({}), column({}));
  EXPECT_EQ(csr.nodes(), 7u);
  EXPECT_EQ(csr.edges(), 0u);
  csr.build(0, column({}), column({}));
  EXPECT_EQ(csr.nodes(), 0u);
  csr.reset();
  EXPECT_EQ(csr.nodes(), 0u);
  EXPECT_EQ(csr.edges(), 0u);
}
