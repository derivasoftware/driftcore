// PoolExecutor: -jN, a fixed pool handing indices out by an atomic counter (PAR P1).
#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <string>

#include "drift/core/exec/PoolExecutor.hpp"
#include "drift/core/exec/Slots.hpp"

using drift::core::exec::IUnit;
using drift::core::exec::PoolExecutor;
using drift::core::exec::Slots;

// counts, in its own slot, how many times each index ran; throws at two indices when asked
class CountUnit : public IUnit {
 public:
  CountUnit(Slots<int>& runs, bool throws) : runs_(runs), throws_(throws) {}
  void run(std::size_t i, std::size_t /*worker*/) const override {
    ++runs_.at(i);
    if (throws_ && (i == 3 || i == 7)) throw std::runtime_error("unit " + std::to_string(i));
  }

 private:
  Slots<int>& runs_;
  bool throws_;
};

TEST(TestPoolExecutor, RunsEveryUnitExactlyOnce) {
  PoolExecutor pool(4);
  Slots<int> runs(1000);
  pool.forEach(runs.size(), CountUnit(runs, false));
  for (std::size_t i = 0; i < runs.size(); ++i) EXPECT_EQ(runs.at(i), 1) << "index " << i;
}

TEST(TestPoolExecutor, RunsFewerUnitsThanJobs) {
  PoolExecutor pool(8);
  Slots<int> runs(3);
  pool.forEach(runs.size(), CountUnit(runs, false));
  EXPECT_EQ(runs.all(), (std::vector<int>{1, 1, 1}));
}

TEST(TestPoolExecutor, RunsNothingForNoUnits) {
  PoolExecutor pool(4);
  Slots<int> runs(0);
  pool.forEach(0, CountUnit(runs, false));
  EXPECT_EQ(runs.size(), 0u);
}

TEST(TestPoolExecutor, RunsEveryUnitAndRethrowsTheLowestIndexsError) {
  PoolExecutor pool(4);
  Slots<int> runs(20);
  try {
    pool.forEach(runs.size(), CountUnit(runs, true));
    FAIL() << "no error came back";
  } catch (const std::runtime_error& error) {
    EXPECT_STREQ(error.what(), "unit 3");
  }
  for (std::size_t i = 0; i < runs.size(); ++i) EXPECT_EQ(runs.at(i), 1) << "index " << i;
}

TEST(TestPoolExecutor, ServesManyPhasesOnTheSameThreads) {
  PoolExecutor pool(3);
  Slots<int> runs(50);
  for (int phase = 0; phase < 20; ++phase) pool.forEach(runs.size(), CountUnit(runs, false));
  for (std::size_t i = 0; i < runs.size(); ++i) EXPECT_EQ(runs.at(i), 20);
  EXPECT_EQ(pool.jobs(), 3u);
}

// the worker a unit is told is one of the pool's: [0, jobs)
class WorkerUnit : public IUnit {
 public:
  explicit WorkerUnit(Slots<std::size_t>& workers) : workers_(workers) {}
  void run(std::size_t i, std::size_t worker) const override { workers_.at(i) = worker; }

 private:
  Slots<std::size_t>& workers_;
};

TEST(TestPoolExecutor, EveryUnitIsToldAWorkerOfThePool) {
  const PoolExecutor pool(4);
  Slots<std::size_t> workers(300);
  pool.forEach(workers.size(), WorkerUnit(workers));
  for (std::size_t w : workers.all()) EXPECT_LT(w, 4u);
}
