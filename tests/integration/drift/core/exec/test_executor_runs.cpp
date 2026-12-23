// exec as a phase runner sees it: every unit once, each result in its own slot, the same slots and the same error
// as -j1 at N = 1, 2, 4, 8 (a hundred times each), and the factory's choice of executor.
// @verifies VER-00329-1
#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/exec/ExecutorFactory.hpp"
#include "drift/core/exec/SequentialExecutor.hpp"
#include "drift/core/exec/Slots.hpp"

using drift::core::exec::ExecutorFactory;
using drift::core::exec::IExecutor;
using drift::core::exec::IUnit;
using drift::core::exec::SequentialExecutor;
using drift::core::exec::Slots;

// a unit of uneven work: reads the read-only input, writes a hash of it into its own slot, and throws at the
// indices it is told to, after writing
class HashUnit : public IUnit {
 public:
  HashUnit(const std::vector<std::uint64_t>& input, Slots<std::uint64_t>& out, std::vector<std::size_t> throwing)
      : input_(input), out_(out), throwing_(std::move(throwing)) {}
  void run(std::size_t i, std::size_t /*worker*/) const override {
    std::uint64_t h = 1469598103934665603ull;
    for (std::size_t k = 0; k < 50 + (i * 37) % 400; ++k) h = (h ^ (input_[i] + k)) * 1099511628211ull;
    out_.at(i) = h;
    for (std::size_t t : throwing_)
      if (t == i) throw std::runtime_error("unit " + std::to_string(i));
  }

 private:
  const std::vector<std::uint64_t>& input_;
  Slots<std::uint64_t>& out_;
  std::vector<std::size_t> throwing_;
};

// counts how many times each index ran, and writes its index plus one into its own slot
class CountingUnit : public IUnit {
 public:
  CountingUnit(std::vector<std::atomic<int>>& runs, Slots<std::size_t>& out) : runs_(runs), out_(out) {}
  void run(std::size_t i, std::size_t /*worker*/) const override {
    runs_[i].fetch_add(1, std::memory_order_relaxed);
    out_.at(i) = i + 1;
  }

 private:
  std::vector<std::atomic<int>>& runs_;
  Slots<std::size_t>& out_;
};

class TestExecutorRuns : public ::testing::Test {
 protected:
  static constexpr std::size_t units = 257;

  std::vector<std::uint64_t> input() const {
    std::vector<std::uint64_t> values(units);
    for (std::size_t i = 0; i < units; ++i) values[i] = i * 2654435761u;
    return values;
  }
};

TEST_F(TestExecutorRuns, TheSlotsAreTheSameAtAnyNumberOfJobs) {
  const std::vector<std::uint64_t> in = input();
  Slots<std::uint64_t> reference(units);
  ExecutorFactory::of(1)->forEach(units, HashUnit(in, reference, {}));
  for (std::size_t jobs : {1u, 2u, 4u, 8u}) {
    const auto executor = ExecutorFactory::of(jobs);
    for (int repeat = 0; repeat < 100; ++repeat) {
      Slots<std::uint64_t> out(units);
      executor->forEach(units, HashUnit(in, out, {}));
      ASSERT_EQ(out.all(), reference.all()) << "jobs " << jobs << ", run " << repeat;
    }
  }
}

// @verifies VER-00330-1
TEST_F(TestExecutorRuns, TheLowestIndexsErrorComesBackAtAnyNumberOfJobs) {
  const std::vector<std::uint64_t> in = input();
  for (std::size_t jobs : {1u, 2u, 4u, 8u}) {
    const auto executor = ExecutorFactory::of(jobs);
    for (int repeat = 0; repeat < 100; ++repeat) {
      Slots<std::uint64_t> out(units);
      try {
        executor->forEach(units, HashUnit(in, out, {200, 41}));
        FAIL() << "no error came back at jobs " << jobs;
      } catch (const std::runtime_error& error) {
        ASSERT_STREQ(error.what(), "unit 41") << "jobs " << jobs << ", run " << repeat;
      }
      for (std::size_t i = 0; i < units; ++i) ASSERT_NE(out.at(i), 0u) << "unit " << i << " did not run";
    }
  }
}

// @verifies VER-00328-1
TEST_F(TestExecutorRuns, EveryUnitRunsExactlyOnceAtAnyNumberOfJobs) {
  for (std::size_t jobs : {1u, 2u, 4u, 8u}) {
    const auto executor = ExecutorFactory::of(jobs);
    for (std::size_t n : {std::size_t{0}, std::size_t{1}, std::size_t{3}, units}) {  // none, fewer than jobs, many
      for (int phase = 0; phase < 20; ++phase) {
        std::vector<std::atomic<int>> runs(n);
        Slots<std::size_t> out(n);
        executor->forEach(n, CountingUnit(runs, out));
        for (std::size_t i = 0; i < n; ++i) ASSERT_EQ(runs[i].load(), 1) << "jobs " << jobs << ", n " << n;
      }
    }
  }
}

TEST_F(TestExecutorRuns, EachUnitsResultLandsInItsOwnSlot) {
  for (std::size_t jobs : {1u, 2u, 4u, 8u}) {
    std::vector<std::atomic<int>> runs(units);
    Slots<std::size_t> out(units);
    ExecutorFactory::of(jobs)->forEach(units, CountingUnit(runs, out));
    for (std::size_t i = 0; i < units; ++i) ASSERT_EQ(out.at(i), i + 1) << "jobs " << jobs;
  }
}

// @verifies VER-00328-1
TEST_F(TestExecutorRuns, AnEmptyPhaseRunsNothingAndReturns) {
  for (std::size_t jobs : {1u, 4u}) {
    std::vector<std::atomic<int>> runs;
    Slots<std::size_t> out(0);
    ExecutorFactory::of(jobs)->forEach(0, CountingUnit(runs, out));
    EXPECT_EQ(out.size(), 0u);
  }
}

// @verifies VER-00331-1
TEST_F(TestExecutorRuns, TheFactoryIsSequentialByDefaultAndForOneJobOrNone) {
  EXPECT_NE(dynamic_cast<SequentialExecutor*>(ExecutorFactory::of().get()), nullptr);
  EXPECT_NE(dynamic_cast<SequentialExecutor*>(ExecutorFactory::of(1).get()), nullptr);
  EXPECT_NE(dynamic_cast<SequentialExecutor*>(ExecutorFactory::of(0).get()), nullptr);
}

// @verifies VER-00331-1
TEST_F(TestExecutorRuns, TheFactoryGivesAPoolForMoreJobsAndOneThreadInWebAssembly) {
  const std::unique_ptr<IExecutor> executor = ExecutorFactory::of(4);
#ifdef __EMSCRIPTEN__
  EXPECT_NE(dynamic_cast<SequentialExecutor*>(executor.get()), nullptr);
  EXPECT_EQ(executor->jobs(), 1u);
#else
  // four, or the machine's threads when it has fewer (REQ-00700-1): a CI runner may have three, and a machine of one
  // thread runs them in sequence
  const std::size_t expected = std::min<std::size_t>(4, ExecutorFactory::most());
  EXPECT_EQ(dynamic_cast<SequentialExecutor*>(executor.get()) == nullptr, expected > 1);
  EXPECT_EQ(executor->jobs(), expected);
#endif
}
