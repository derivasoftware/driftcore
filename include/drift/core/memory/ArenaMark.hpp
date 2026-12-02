#ifndef DRIFT_CORE_MEMORY_ARENAMARK_HPP
#define DRIFT_CORE_MEMORY_ARENAMARK_HPP

#include <cstddef>

namespace drift {
namespace core {
namespace memory {

/// Where an Arena stands: the chunk being filled and the bytes used in it.
struct ArenaMark {
  std::size_t chunk = 0;
  std::size_t used = 0;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_ARENAMARK_HPP
