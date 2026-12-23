#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/exec/ExecutorFactory.hpp"
#include "drift/core/exec/IUnit.hpp"
#include "drift/core/exec/PoolExecutor.hpp"
#include "drift/core/exec/SequentialExecutor.hpp"
#include "drift/core/exec/Slots.hpp"

namespace {

/// Writes i * i into slot i, the worker it ran on into another, and throws at the indices it is given.
class Squares : public drift::core::exec::IUnit {
 public:
  Squares(drift::core::exec::Slots<std::size_t>& out, drift::core::exec::Slots<std::size_t>& workers, std::vector<std::size_t> throwing)
      : out_(out), workers_(workers), throwing_(std::move(throwing)) {}
  void run(std::size_t i, std::size_t worker) const override {
    out_.at(i) = i * i;
    workers_.at(i) = worker;
    for (const std::size_t t : throwing_)
      if (t == i) throw std::runtime_error("unit " + std::to_string(i));
  }

 private:
  drift::core::exec::Slots<std::size_t>& out_;
  drift::core::exec::Slots<std::size_t>& workers_;
  std::vector<std::size_t> throwing_;
};

/// What a phase of n units leaves, and the error it ends with ("" for none), on an executor.
std::pair<std::vector<std::size_t>, std::string> phase(const drift::core::exec::IExecutor& executor, std::size_t n,
                                                       std::vector<std::size_t> throwing, std::vector<std::size_t>* workers = nullptr) {
  drift::core::exec::Slots<std::size_t> out(n);
  drift::core::exec::Slots<std::size_t> ran(n);
  std::string error;
  try {
    executor.forEach(n, Squares(out, ran, std::move(throwing)));
  } catch (const std::runtime_error& e) {
    error = e.what();
  }
  if (workers) *workers = ran.all();
  return {out.all(), error};
}

/// -jN is at most the machine's threads (REQ-00700-1): asked for four thousand, or for one more than it has, the
/// factory gives most() jobs, at least one, and the phase's results are those of one thread.
// @verifies VER-00700-1
TEST(TestExecutorLimits, JobsPastTheMachinesThreadsAreTheMachinesThreads) {
  using drift::core::exec::ExecutorFactory;
  const std::size_t most = ExecutorFactory::most();
  ASSERT_GE(most, 1u);
  EXPECT_EQ(ExecutorFactory::of(4000)->jobs(), most);
  EXPECT_EQ(ExecutorFactory::of(most + 1)->jobs(), most);
  EXPECT_EQ(ExecutorFactory::of(1)->jobs(), 1u);
  const auto expected = phase(drift::core::exec::SequentialExecutor(), 500, {7, 300});
  EXPECT_EQ(phase(*ExecutorFactory::of(4000), 500, {7, 300}), expected);
  EXPECT_EQ(expected.second, "unit 7");
}

/// A pool that cannot make every thread it is asked for runs with the ones it made (REQ-00701-1): three of eight,
/// or none, in which case every unit runs in the calling thread as worker 0; jobs() says so, and the results and the
/// error are those of one thread.
// @verifies VER-00701-1
TEST(TestExecutorLimits, APoolThatCannotMakeEveryThreadRunsWithTheOnesItMade) {
  const auto expected = phase(drift::core::exec::SequentialExecutor(), 300, {11, 250});
  const drift::core::exec::PoolExecutor three(8, 3);
  EXPECT_EQ(three.jobs(), 3u);
  std::vector<std::size_t> workers;
  for (int round = 0; round < 50; ++round) {
    EXPECT_EQ(phase(three, 300, {11, 250}, &workers), expected);
    for (const std::size_t w : workers) EXPECT_LT(w, 3u);
  }
  const drift::core::exec::PoolExecutor none(8, 0);
  EXPECT_EQ(none.jobs(), 1u);
  EXPECT_EQ(phase(none, 300, {11, 250}, &workers), expected);
  for (const std::size_t w : workers) EXPECT_EQ(w, 0u);
  EXPECT_EQ(phase(none, 0, {}), phase(drift::core::exec::SequentialExecutor(), 0, {}));
}

}  // namespace
