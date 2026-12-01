#ifndef DRIFT_CORE_MEMORY_POISON_HPP
#define DRIFT_CORE_MEMORY_POISON_HPP

#include <cstddef>

#ifdef __SANITIZE_ADDRESS__
#include <sanitizer/asan_interface.h>
#endif

namespace drift {
namespace core {
namespace memory {

/// The R cells of the design's invalidation table (w2:pC's review, #2): what a rewind, a reset or the spare room past
/// the use gives back stays in the block but is poisoned under AddressSanitizer, so a read through a stale pointer,
/// offset or view is reported instead of silently reading zeros or new data. Outside ASan builds it does nothing (GCC
/// and Clang both say __SANITIZE_ADDRESS__ with -fsanitize=address). Not for: anything but the module's own blocks.
class Poison {
 public:
  static void bytes(const void* at, std::size_t size) noexcept {
#ifdef __SANITIZE_ADDRESS__
    ASAN_POISON_MEMORY_REGION(at, size);
#else
    static_cast<void>(at);
    static_cast<void>(size);
#endif
  }
  static void clear(const void* at, std::size_t size) noexcept {
#ifdef __SANITIZE_ADDRESS__
    ASAN_UNPOISON_MEMORY_REGION(at, size);
#else
    static_cast<void>(at);
    static_cast<void>(size);
#endif
  }
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_POISON_HPP
