#ifndef DRIFT_CORE_MEMORY_MISUSE_HPP
#define DRIFT_CORE_MEMORY_MISUSE_HPP

namespace drift {
namespace core {
namespace memory {

/// What a checked build does with a misuse of the memory module (the Owner, 2026-12-01: misuse aborts with a message
/// in checked builds, noexcept is kept): a row, offset, id, node, mark, alignment or operand the caller got wrong. It
/// prints the type and operation and what was wrong, and aborts. In a coverage build (DRIFT_MEMORY_COVERAGE) it
/// writes the profile first, so a death test's child keeps its counts (w2:p23). Not for: limits and exhausted memory,
/// which throw.
class Misuse {
 public:
  [[noreturn]] static void stop(const char* where, const char* what) noexcept;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

// Checks a precondition in checked builds (DRIFT_MEMORY_CHECKS: Debug, sanitizer and test builds); nothing in Release.
#if defined(DRIFT_MEMORY_CHECKS)
#define DRIFT_MEMORY_EXPECT(condition, where, what) \
  ((condition) ? static_cast<void>(0) : ::drift::core::memory::Misuse::stop(where, what))
#else
#define DRIFT_MEMORY_EXPECT(condition, where, what) static_cast<void>(0)
#endif

#endif  // DRIFT_CORE_MEMORY_MISUSE_HPP
