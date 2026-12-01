#include "drift/core/memory/WorkerArenas.hpp"

#include <algorithm>

namespace drift {
namespace core {
namespace memory {

WorkerArenas::WorkerArenas(std::size_t workers, std::size_t estimate) {
  DRIFT_MEMORY_EXPECT(workers != 0, "WorkerArenas::WorkerArenas", "a phase with no worker");
  const std::size_t count = std::max<std::size_t>(workers, 1);
  arenas_.reserve(count);
  for (std::size_t w = 0; w < count; ++w) arenas_.push_back(std::make_unique<Arena>(estimate));
}

void WorkerArenas::reset() noexcept {
  for (const auto& arena : arenas_) arena->reset();
}

std::size_t WorkerArenas::highWater() const noexcept {
  std::size_t most = 0;
  for (const auto& arena : arenas_) most = std::max(most, arena->highWater());
  return most;
}

std::size_t WorkerArenas::chunks() const noexcept {
  std::size_t count = 0;
  for (const auto& arena : arenas_) count += arena->chunks();
  return count;
}

}  // namespace memory
}  // namespace core
}  // namespace drift
