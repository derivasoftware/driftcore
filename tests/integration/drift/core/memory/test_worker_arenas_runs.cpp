// WorkerArenas: one Arena per worker of a parallel phase (REQ-00520-1, REQ-00521-1, REQ-00522-1). The phases run on
// real threads, so the TSan build of these tests is the race check the design asks for (MEMORY-TEST-CATALOGUE.md
// section 11: TH1, TH2, TH5, TH6). Misuse (a worker past the count) aborts in checked builds: a death test elsewhere.
// @verifies VER-00587-1
#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory_resource>
#include <numeric>
#include <set>
#include <thread>
#include <vector>

#include "drift/core/memory/WorkerArenas.hpp"

namespace {

using drift::core::memory::Arena;
using drift::core::memory::WorkerArenas;

class TestWorkerArenasRuns : public ::testing::Test {
 protected:
  /// Unit u's result: a pmr vector built on the worker's arena, then summed. Unit u is done by worker u % workers.
  static std::uint64_t unit(Arena& arena, std::size_t u) {
    std::pmr::vector<std::uint64_t> values(&arena);
    for (std::uint64_t i = 0; i < 200 + u % 50; ++i) values.push_back(i * (u + 1));
    return std::accumulate(values.begin(), values.end(), std::uint64_t{0});
  }

  /// One phase: `units` units over the workers, each worker on its own thread and its own arena; results by unit.
  static std::vector<std::uint64_t> phase(WorkerArenas& arenas, std::size_t units) {
    std::vector<std::uint64_t> results(units);
    std::vector<std::thread> threads;
    for (std::size_t w = 0; w < arenas.workers(); ++w)
      threads.emplace_back([&arenas, &results, units, w] {
        for (std::size_t u = w; u < units; u += arenas.workers()) results[u] = unit(arenas.of(w), u);
      });
    for (std::thread& t : threads) t.join();  // the join is the happens-before every later read relies on (TH2)
    return results;
  }
};

TEST_F(TestWorkerArenasRuns, EachWorkerHasAnArenaOfItsOwn) {
  for (std::size_t workers : {1u, 2u, 8u}) {
    WorkerArenas arenas(workers, 4096);
    ASSERT_EQ(arenas.workers(), workers);
    std::set<const Arena*> distinct;
    for (std::size_t w = 0; w < workers; ++w) distinct.insert(&arenas.of(w));
    EXPECT_EQ(distinct.size(), workers);
    // the same worker gets the same arena for the whole phase
    for (std::size_t w = 0; w < workers; ++w) EXPECT_EQ(&arenas.of(w), &arenas.of(w));
    phase(arenas, 64);
    // every worker allocated in its own arena only
    for (std::size_t w = 0; w < workers; ++w) EXPECT_GT(arenas.of(w).allocations(), 0u) << "worker " << w;
  }
}

TEST_F(TestWorkerArenasRuns, UnitsGiveTheSameResultsAtAnyNumberOfWorkers) {
  WorkerArenas one(1, 4096);
  const std::vector<std::uint64_t> expected = phase(one, 200);
  for (std::size_t workers : {2u, 8u}) {
    WorkerArenas many(workers, 4096);
    EXPECT_EQ(phase(many, 200), expected) << workers << " workers";
  }
}

// @verifies VER-00588-1
TEST_F(TestWorkerArenasRuns, AResetKeepsEveryWorkersChunksForTheNextPhase) {
  WorkerArenas arenas(4, 256);  // small: the first phase opens chunks
  phase(arenas, 400);
  const std::size_t chunks = arenas.chunks();
  std::size_t busiest = 0;
  for (std::size_t w = 0; w < arenas.workers(); ++w) busiest = std::max(busiest, arenas.of(w).highWater());
  EXPECT_EQ(arenas.highWater(), busiest);  // the most any one worker held, not the sum
  arenas.reset();
  for (std::size_t w = 0; w < arenas.workers(); ++w) EXPECT_EQ(arenas.of(w).inUse(), 0u);
  EXPECT_EQ(arenas.chunks(), chunks);
  phase(arenas, 400);  // the same work again: no new chunk in any arena (TH5)
  EXPECT_EQ(arenas.chunks(), chunks);
}

// @verifies VER-00590-1
TEST_F(TestWorkerArenasRuns, NoTwoWorkersArenasShareACacheLine) {
  WorkerArenas arenas(8, 256);
  EXPECT_EQ(alignof(Arena) % 64, 0u);
  EXPECT_EQ(sizeof(Arena) % 64, 0u);
  for (std::size_t w = 0; w < arenas.workers(); ++w) {
    const auto at = reinterpret_cast<std::uintptr_t>(&arenas.of(w));
    EXPECT_EQ(at % 64, 0u) << "worker " << w;
    for (std::size_t v = 0; v < w; ++v) {
      const auto other = reinterpret_cast<std::uintptr_t>(&arenas.of(v));
      const std::uintptr_t lo = std::min(at, other), hi = std::max(at, other);
      EXPECT_GE(hi - lo, sizeof(Arena)) << "workers " << v << " and " << w;
    }
  }
}

// REQ: WorkerArenas, a worker past the count (catalogue W1, TH7)
TEST_F(TestWorkerArenasRuns, AWorkerPastTheCountStopsInACheckedBuild) {
#ifdef DRIFT_MEMORY_CHECKS
  WorkerArenas arenas(4, 256);
  EXPECT_DEATH(static_cast<void>(arenas.of(4)), "WorkerArenas::of");
  EXPECT_DEATH(WorkerArenas none(0, 256), "WorkerArenas::WorkerArenas");
#else
  GTEST_SKIP() << "a misuse is checked only when DRIFT_MEMORY_CHECKS is on";
#endif
}

// REQ: WorkerArenas' high water, the busiest worker's (catalogue TH5)
// @verifies VER-00589-1
TEST_F(TestWorkerArenasRuns, TheHighWaterIsTheBusiestWorkers) {
  WorkerArenas arenas(4, 256);
  const std::size_t sizes[] = {64, 4096, 512, 1024};
  for (std::size_t w = 0; w < 4; ++w) static_cast<void>(arenas.of(w).allocate(sizes[w], 8));
  std::size_t busiest = 0;
  for (std::size_t w = 0; w < 4; ++w) busiest = std::max(busiest, arenas.of(w).highWater());
  EXPECT_EQ(arenas.highWater(), busiest);
  EXPECT_EQ(arenas.highWater(), arenas.of(1).highWater());  // the max, not the sum
  arenas.reset();
  EXPECT_EQ(arenas.highWater(), busiest);  // the next phase's estimate survives the reset
}

}  // namespace
