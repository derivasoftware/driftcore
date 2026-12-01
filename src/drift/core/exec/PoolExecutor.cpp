#include "drift/core/exec/PoolExecutor.hpp"

#include <algorithm>
#include <new>
#include <system_error>

namespace drift {
namespace core {
namespace exec {

PoolExecutor::PoolExecutor(std::size_t jobs, std::size_t limit) {
  const std::size_t count = std::max<std::size_t>(jobs, 1);
  threads_.reserve(count);
  for (std::size_t t = 0; t < count; ++t) {
    if (t >= limit) break;  // as the system refusing a thread would (REQ-00701-1)
    try {
      threads_.emplace_back([this, t] { work(t); });
    } catch (const std::system_error&) {
      break;  // no more threads: the pool runs with the workers it has
    } catch (const std::bad_alloc&) {
      break;  // no room for a thread's state: the same
    }
  }
}

PoolExecutor::~PoolExecutor() {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    stop_ = true;
  }
  start_.notify_all();
  for (std::thread& thread : threads_) thread.join();
}

void PoolExecutor::forEach(std::size_t n, const IUnit& unit) const {
  if (n == 0) return;
  if (threads_.empty()) {  // not one thread could be made: every unit in the calling thread, as worker 0 (REQ-00701-1)
    std::exception_ptr first;
    for (std::size_t i = 0; i < n; ++i) {
      try {
        unit.run(i, 0);
      } catch (...) {
        if (!first) first = std::current_exception();  // the lowest index's, after every unit has run
      }
    }
    if (first) std::rethrow_exception(first);
    return;
  }
  std::lock_guard<std::mutex> turn(call_);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    unit_ = &unit;
    n_ = n;
    next_.store(0, std::memory_order_relaxed);
    errors_.assign(n, nullptr);
    running_ = threads_.size();
    ++generation_;
  }
  start_.notify_all();
  std::exception_ptr first;
  {
    std::unique_lock<std::mutex> lock(mutex_);
    done_.wait(lock, [this] { return running_ == 0; });  // the barrier: every unit has finished
    unit_ = nullptr;
    for (const std::exception_ptr& error : errors_) {
      if (error) {
        first = error;
        break;
      }
    }
    errors_.clear();
  }
  if (first) std::rethrow_exception(first);
}

std::size_t PoolExecutor::jobs() const { return std::max<std::size_t>(threads_.size(), 1); }

void PoolExecutor::work(std::size_t worker) const {
  std::size_t seen = 0;
  for (;;) {
    {
      std::unique_lock<std::mutex> lock(mutex_);
      start_.wait(lock, [this, seen] { return stop_ || generation_ != seen; });
      if (stop_) return;
      seen = generation_;
    }
    drain(worker);
    {
      std::lock_guard<std::mutex> lock(mutex_);
      if (--running_ == 0) done_.notify_one();
    }
  }
}

void PoolExecutor::drain(std::size_t worker) const {
  for (;;) {
    const std::size_t i = next_.fetch_add(1, std::memory_order_relaxed);
    if (i >= n_) return;
    try {
      unit_->run(i, worker);
    } catch (...) {
      errors_[i] = std::current_exception();  // each index its own place: no two threads write one
    }
  }
}

}  // namespace exec
}  // namespace core
}  // namespace drift
