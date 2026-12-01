// SequentialExecutor: -j1, every index in order on the calling thread (PAR P1).
#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/exec/SequentialExecutor.hpp"

using drift::core::exec::IUnit;
using drift::core::exec::SequentialExecutor;

// records the order the indices ran in, and throws at the indices it is told to
class OrderUnit : public IUnit {
 public:
  OrderUnit(std::vector<std::size_t>& order, std::vector<std::size_t> throwing)
      : order_(order), throwing_(std::move(throwing)) {}
  void run(std::size_t i, std::size_t /*worker*/) const override {
    order_.push_back(i);
    for (std::size_t t : throwing_)
      if (t == i) throw std::runtime_error("unit " + std::to_string(i));
  }

 private:
  std::vector<std::size_t>& order_;
  std::vector<std::size_t> throwing_;
};

TEST(TestSequentialExecutor, RunsEveryIndexOnceInOrder) {
  std::vector<std::size_t> order;
  SequentialExecutor().forEach(5, OrderUnit(order, {}));
  EXPECT_EQ(order, (std::vector<std::size_t>{0, 1, 2, 3, 4}));
}

TEST(TestSequentialExecutor, RunsNothingForNoUnits) {
  std::vector<std::size_t> order;
  SequentialExecutor().forEach(0, OrderUnit(order, {}));
  EXPECT_TRUE(order.empty());
}

TEST(TestSequentialExecutor, RunsEveryUnitAndRethrowsTheLowestIndexsError) {
  std::vector<std::size_t> order;
  try {
    SequentialExecutor().forEach(6, OrderUnit(order, {4, 2}));
    FAIL() << "no error came back";
  } catch (const std::runtime_error& error) {
    EXPECT_STREQ(error.what(), "unit 2");
  }
  EXPECT_EQ(order.size(), 6u);
}

TEST(TestSequentialExecutor, HasOneJob) { EXPECT_EQ(SequentialExecutor().jobs(), 1u); }

class SequentialWorkerUnit : public IUnit {
 public:
  explicit SequentialWorkerUnit(std::vector<std::size_t>& workers) : workers_(workers) {}
  void run(std::size_t /*i*/, std::size_t worker) const override { workers_.push_back(worker); }

 private:
  std::vector<std::size_t>& workers_;
};

TEST(TestSequentialExecutor, TheWorkerIsAlwaysZero) {
  std::vector<std::size_t> workers;
  SequentialExecutor().forEach(5, SequentialWorkerUnit(workers));
  EXPECT_EQ(workers, std::vector<std::size_t>(5, 0));
}
