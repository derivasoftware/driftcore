#ifndef DRIFT_CORE_TEST_MEMORY_FAILURES_HPP
#define DRIFT_CORE_TEST_MEMORY_FAILURES_HPP

// The drivers' block failure (Step::fail): the design's BlockSource seam (SE1) in a DRIFT_MEMORY_TESTING build; in
// any other build, or before BlockSource exists, nothing fails and the steps run as drawn.

#include <cstddef>

#if defined(DRIFT_MEMORY_TESTING) && __has_include("drift/core/memory/BlockSource.hpp")
#include "drift/core/memory/BlockSource.hpp"
#define DRIFT_TEST_BLOCK_FAILURES 1
#endif

namespace drift {
namespace core {
namespace test {

/// Make the nth block request from now fail with std::bad_alloc; 0 lets every request through.
inline void failBlockAt(std::size_t nth) {
#ifdef DRIFT_TEST_BLOCK_FAILURES
  memory::BlockSource::failAt(nth);
#else
  static_cast<void>(nth);
#endif
}

}  // namespace test
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_TEST_MEMORY_FAILURES_HPP
