// ExecutorFactory: Sequential for -j1 and in WebAssembly, a pool otherwise (PAR P1).
#include <gtest/gtest.h>

#include <algorithm>

#include "drift/core/exec/ExecutorFactory.hpp"
#include "drift/core/exec/PoolExecutor.hpp"
#include "drift/core/exec/SequentialExecutor.hpp"

using drift::core::exec::ExecutorFactory;
using drift::core::exec::PoolExecutor;
using drift::core::exec::SequentialExecutor;

TEST(TestExecutorFactory, GivesTheSequentialExecutorForOneJobOrNone) {
  EXPECT_NE(dynamic_cast<SequentialExecutor*>(ExecutorFactory::of(1).get()), nullptr);
  EXPECT_NE(dynamic_cast<SequentialExecutor*>(ExecutorFactory::of(0).get()), nullptr);
}

TEST(TestExecutorFactory, GivesAPoolOfThatManyThreadsForMoreJobs) {
  const auto executor = ExecutorFactory::of(4);
#ifdef __EMSCRIPTEN__
  EXPECT_NE(dynamic_cast<SequentialExecutor*>(executor.get()), nullptr);
#else
  // four, or the machine's threads when it has fewer (REQ-00700-1): a CI runner may have three, and a machine of one
  // thread runs them in sequence
  const std::size_t expected = std::min<std::size_t>(4, ExecutorFactory::most());
  if (expected > 1) {
    EXPECT_NE(dynamic_cast<PoolExecutor*>(executor.get()), nullptr);
  } else {
    EXPECT_NE(dynamic_cast<SequentialExecutor*>(executor.get()), nullptr);
  }
  EXPECT_EQ(executor->jobs(), expected);
#endif
}

TEST(TestExecutorFactory, IsSequentialByDefault) {
  EXPECT_NE(dynamic_cast<SequentialExecutor*>(ExecutorFactory::of().get()), nullptr);
}
