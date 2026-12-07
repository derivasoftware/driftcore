#ifndef DRIFT_CORE_TEST_BUDGET_HPP
#define DRIFT_CORE_TEST_BUDGET_HPP

// A cost is counted in the instructions the code executes, not the time it takes (DDEV-1655): a time asks the machine
// as much as the code, and two timings taken one after the other on a busy runner do not even share its load. The
// instructions executed for the same work are the same on any machine, so a ratio of two counts is exact.
//
// The counter is prueba's (prueba::Instructions), the fleet's test harness. prueba is private, so a build with no copy
// of it (an outsider's, from GitHub) has no counter, and the test skips saying so, as it does where the machine cannot
// count (Windows, macOS, perf_event_paranoid above 2). A cost never falls back to the clock; the clock only guards
// against a hang (kHangSeconds), which every test checks first, so CI still catches a runaway.

#include <chrono>
#include <string>
#include <utility>

#include "BudgetCount.hpp"

#if __has_include(<prueba/Instructions.hpp>)
#include <prueba/Instructions.hpp>
#define DRIFT_CORE_BUDGET_COUNTER 1
#endif

namespace drift {
namespace core {
namespace test {

/// The instructions a test's block executes.
class Budget {
 public:
  /// The user-space instructions `block` executes, with the threads it starts and waits for.
  template <typename Block>
  static BudgetCount count(Block&& block) {
    const auto start = std::chrono::steady_clock::now();
#ifdef DRIFT_CORE_BUDGET_COUNTER
    const prueba::Count c = prueba::Instructions::count(std::forward<Block>(block));
    BudgetCount counted{c.counted, c.instructions, c.counter, c.reason};
#else
    std::forward<Block>(block)();
    BudgetCount counted{false, 0, "",
                        "prueba's instruction counter is not reachable from this build (configure with "
                        "-DPRUEBA_INCLUDE_DIR=<prueba>/src/prueba/include or -DFETCHCONTENT_SOURCE_DIR_PRUEBA=<prueba>)"};
#endif
    counted.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    return counted;
  }

  /// The hang guard: a block that took longer hung. Not a cost: far over the slowest of these blocks in any build, so
  /// it fails on a runaway only, and it runs on every machine, the counter or not.
  static constexpr double kHangSeconds = 10;

  /// Why `count` gives a cost no answer; empty when it was counted.
  static std::string whyNot(const BudgetCount& count) { return count.counted ? "" : "no instruction counter: " + count.reason; }
};

}  // namespace test
}  // namespace core
}  // namespace drift

#endif
