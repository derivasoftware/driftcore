#ifndef DRIFT_CORE_EXEC_POOLEXECUTOR_HPP
#define DRIFT_CORE_EXEC_POOLEXECUTOR_HPP

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <exception>
#include <limits>
#include <mutex>
#include <thread>
#include <vector>

#include "drift/core/exec/IExecutor.hpp"

namespace drift {
namespace core {
namespace exec {

/// -jN: a fixed pool of N threads, made once and joined when the pool is destroyed. Each forEach hands the indices
/// out through an atomic counter, waits at a barrier until every unit has finished, and keeps one error per index so
/// the lowest index's is the one rethrown. One forEach at a time: concurrent callers take turns.
/// Not copyable: its mutexes and threads are not.
class PoolExecutor : public IExecutor {
 public:
  /// A pool of `jobs` threads, as many as the system lets it make (REQ-00701-1): a thread it cannot create, or one past
  /// `limit` (a test's stand-in for the system's refusal), ends the making; it runs with the workers it has, and with
  /// none it runs every unit in the calling thread. jobs() says how many it has. The result is the same either way.
  explicit PoolExecutor(std::size_t jobs, std::size_t limit = std::numeric_limits<std::size_t>::max());
  ~PoolExecutor() override;

  void forEach(std::size_t n, const IUnit& unit) const override;
  std::size_t jobs() const override;

 private:
  void work(std::size_t worker) const;
  void drain(std::size_t worker) const;

  std::vector<std::thread> threads_;
  mutable std::mutex call_;   // one phase at a time
  mutable std::mutex mutex_;  // the phase's hand-over and its barrier
  mutable std::condition_variable start_;
  mutable std::condition_variable done_;
  mutable const IUnit* unit_ = nullptr;
  mutable std::size_t n_ = 0;
  mutable std::atomic<std::size_t> next_{0};
  mutable std::vector<std::exception_ptr> errors_;
  mutable std::size_t running_ = 0;
  mutable std::size_t generation_ = 0;
  mutable bool stop_ = false;
};

}  // namespace exec
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_EXEC_POOLEXECUTOR_HPP
