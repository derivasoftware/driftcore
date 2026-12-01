// ExecutorFactory: Sequential for -j1 and in WebAssembly, a pool otherwise (PAR P1).
#include <gtest/gtest.h>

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
  EXPECT_NE(dynamic_cast<PoolExecutor*>(executor.get()), nullptr);
  EXPECT_EQ(executor->jobs(), 4u);
#endif
}

TEST(TestExecutorFactory, IsSequentialByDefault) {
  EXPECT_NE(dynamic_cast<SequentialExecutor*>(ExecutorFactory::of().get()), nullptr);
}
