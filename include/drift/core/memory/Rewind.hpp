#ifndef DRIFT_CORE_MEMORY_REWIND_HPP
#define DRIFT_CORE_MEMORY_REWIND_HPP

#include <cstdint>

#include "drift/core/memory/Arena.hpp"
#include "drift/core/memory/Region.hpp"

namespace drift {
namespace core {
namespace memory {

/// Rewinds a Region to where it was when made, as it goes out of scope: one backtracking step.
class RegionRewind {
 public:
  explicit RegionRewind(Region& region) : region_(region), mark_(region.mark()) {}
  RegionRewind(const RegionRewind&) = delete;
  ~RegionRewind() { region_.rewind(mark_); }

 private:
  Region& region_;
  std::uint32_t mark_;
};

/// Rewinds an Arena to where it was when made, as it goes out of scope: one backtracking step.
class ArenaRewind {
 public:
  explicit ArenaRewind(Arena& arena) : arena_(arena), mark_(arena.mark()) {}
  ArenaRewind(const ArenaRewind&) = delete;
  ~ArenaRewind() { arena_.rewind(mark_); }

 private:
  Arena& arena_;
  ArenaMark mark_;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_REWIND_HPP
