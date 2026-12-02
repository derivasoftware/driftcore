#ifndef DRIFT_CORE_MEMORY_ARENAREWIND_HPP
#define DRIFT_CORE_MEMORY_ARENAREWIND_HPP

#include <cstdint>

#include "drift/core/memory/Arena.hpp"

namespace drift {
namespace core {
namespace memory {

/// Rewinds an Arena to where it was when made, as it goes out of scope. Declared before the containers it covers, so
/// they are destroyed first. Not for: crossing a reset.
class ArenaRewind {
 public:
  explicit ArenaRewind(Arena& arena) noexcept : arena_(arena), mark_(arena.mark()) {}
  ArenaRewind(ArenaRewind&&) = delete;  // and so no copy and no assignment
  ~ArenaRewind() { arena_.rewind(mark_); }

 private:
  Arena& arena_;
  ArenaMark mark_;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_ARENAREWIND_HPP
