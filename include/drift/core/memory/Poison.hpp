#ifndef DRIFT_CORE_MEMORY_POISON_HPP
#define DRIFT_CORE_MEMORY_POISON_HPP

#include <cstddef>

// the sanitizer's own header says whether ASan is on, for GCC (__SANITIZE_ADDRESS__) and Clang (__has_feature) alike:
// its macros poison under ASan and do nothing otherwise (w2:pC: Clang 18 does not define __SANITIZE_ADDRESS__)
#ifdef __has_include
#if __has_include(<sanitizer/asan_interface.h>)
#include <sanitizer/asan_interface.h>
#endif
#endif

namespace drift {
namespace core {
namespace memory {

/// The R cells of the design's invalidation table (w2:pC's review, #2): what a rewind, a reset or the spare room past
/// the use gives back stays in the block but is poisoned under AddressSanitizer, so a read through a stale pointer,
/// offset or view is reported instead of silently reading zeros or new data. Outside ASan builds it does nothing. Not for: anything but the module's own blocks.
class Poison {
 public:
  static void bytes(const void* at, std::size_t size) noexcept {
#ifdef ASAN_POISON_MEMORY_REGION
    ASAN_POISON_MEMORY_REGION(at, size);
#else
    static_cast<void>(at);
    static_cast<void>(size);
#endif
  }
  static void clear(const void* at, std::size_t size) noexcept {
#ifdef ASAN_UNPOISON_MEMORY_REGION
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
