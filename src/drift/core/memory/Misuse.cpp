#include "drift/core/memory/Misuse.hpp"

#include <cstdio>
#include <cstdlib>

#if defined(DRIFT_MEMORY_COVERAGE)
extern "C" int __llvm_profile_write_file(void);
#endif

namespace drift {
namespace core {
namespace memory {

void Misuse::stop(const char* where, const char* what) noexcept {
  std::fprintf(stderr, "drift::core::memory misuse: %s: %s\n", where, what);
  std::fflush(stderr);
#if defined(DRIFT_MEMORY_COVERAGE)
  __llvm_profile_write_file();  // abort() skips the exit handlers that would write it
#endif
  std::abort();
}

}  // namespace memory
}  // namespace core
}  // namespace drift
