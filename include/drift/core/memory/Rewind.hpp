#ifndef DRIFT_CORE_MEMORY_REWIND_HPP
#define DRIFT_CORE_MEMORY_REWIND_HPP

#include <cstdint>

#include "drift/core/memory/Arena.hpp"
#include "drift/core/memory/Region.hpp"

namespace drift {
namespace core {
namespace memory {

/// Rewinds a Region to where it was when made, as it goes out of scope: one backtracking step. Its destructor never
/// throws; a reset of the region under it is a misuse. Not for: crossing a reset.
class RegionRewind {
 public:
  explicit RegionRewind(Region& region) noexcept : region_(region), mark_(region.mark()) {}
  RegionRewind(const RegionRewind&) = delete;
  RegionRewind& operator=(const RegionRewind&) = delete;
  ~RegionRewind() { region_.rewind(mark_); }

 private:
  Region& region_;
  std::uint32_t mark_;
};

/// Rewinds an Arena to where it was when made, as it goes out of scope. Declared before the containers it covers, so
/// they are destroyed first. Not for: crossing a reset.
class ArenaRewind {
 public:
  explicit ArenaRewind(Arena& arena) noexcept : arena_(arena), mark_(arena.mark()) {}
  ArenaRewind(const ArenaRewind&) = delete;
  ArenaRewind& operator=(const ArenaRewind&) = delete;
  ~ArenaRewind() { arena_.rewind(mark_); }

 private:
  Arena& arena_;
  ArenaMark mark_;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_REWIND_HPP
