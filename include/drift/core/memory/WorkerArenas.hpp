#ifndef DRIFT_CORE_MEMORY_WORKERARENAS_HPP
#define DRIFT_CORE_MEMORY_WORKERARENAS_HPP

#include <cstddef>
#include <memory>
#include <vector>

#include "drift/core/memory/Arena.hpp"
#include "drift/core/memory/Misuse.hpp"

namespace drift {
namespace core {
namespace memory {

/// One Arena per worker of a parallel phase, made before it, each at an address that never changes and on cache lines
/// of its own. A unit writes only its worker's arena; the phase's owner resets them after the join. Nothing is locked.
/// Not for: sharing an Arena; memory that outlives the phase's reset.
class WorkerArenas {
 public:
  WorkerArenas(std::size_t workers, std::size_t estimate);

  Arena& of(std::size_t worker) noexcept {
    DRIFT_MEMORY_EXPECT(worker < arenas_.size(), "WorkerArenas::of", "a worker past the count");
    return *arenas_[worker];
  }
  std::size_t workers() const noexcept { return arenas_.size(); }
  void reset() noexcept;
  std::size_t highWater() const noexcept;  ///< the busiest worker's: the next phase's estimate per worker
  std::size_t chunks() const noexcept;     ///< every arena's chunks together: a diagnostic count

 private:
  std::vector<std::unique_ptr<Arena>> arenas_;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_WORKERARENAS_HPP
