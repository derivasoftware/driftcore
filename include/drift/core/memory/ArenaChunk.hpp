#ifndef DRIFT_CORE_MEMORY_ARENACHUNK_HPP
#define DRIFT_CORE_MEMORY_ARENACHUNK_HPP

#include <cstddef>

namespace drift {
namespace core {
namespace memory {

/// One block of an Arena and how far it was filled when the arena moved past it.
struct ArenaChunk {
  std::byte* bytes = nullptr;
  std::size_t size = 0;
  std::size_t filled = 0;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_ARENACHUNK_HPP
