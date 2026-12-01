// WorkerArenas: one Arena per worker of a parallel phase.
#include <gtest/gtest.h>

#include <cstdint>
#include <memory_resource>
#include <vector>

#include "drift/core/memory/WorkerArenas.hpp"
#include "memory_test_build.hpp"

using drift::core::memory::Arena;
using drift::core::memory::WorkerArenas;

TEST(TestWorkerArenas, EachWorkerHasADistinctArenaAtAFixedAddress) {
  WorkerArenas workers(3, 256);
  EXPECT_EQ(workers.workers(), 3u);
  Arena* first = &workers.of(0);
  EXPECT_NE(&workers.of(0), &workers.of(1));
  EXPECT_NE(&workers.of(1), &workers.of(2));
  static_cast<void>(workers.of(0).allocate(1000, 8));
  EXPECT_EQ(&workers.of(0), first);
  EXPECT_EQ(workers.chunks(), 4u);  // worker 0 took a second chunk
}

TEST(TestWorkerArenas, TheHighWaterIsTheBusiestWorkersAndAResetKeepsTheChunks) {
  WorkerArenas workers(2, 256);
  static_cast<void>(workers.of(0).allocate(100, 8));
  static_cast<void>(workers.of(1).allocate(700, 8));
  const std::size_t busiest = workers.of(1).highWater();
  EXPECT_EQ(workers.highWater(), busiest);
  const std::size_t chunks = workers.chunks();
  workers.reset();
  EXPECT_EQ(workers.of(0).inUse(), 0u);
  EXPECT_EQ(workers.of(1).inUse(), 0u);
  EXPECT_EQ(workers.chunks(), chunks);
  EXPECT_EQ(workers.highWater(), busiest);
}

TEST(TestWorkerArenas, AWorkerPastTheCountAndNoWorkerAreMisuses) {
  WorkerArenas workers(2, 256);
  DRIFT_EXPECT_MISUSE_ABORTS(static_cast<void>(workers.of(2)));
  DRIFT_EXPECT_MISUSE_ABORTS(WorkerArenas none(0, 256));
}
