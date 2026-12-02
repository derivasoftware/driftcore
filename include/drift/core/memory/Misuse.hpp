#ifndef DRIFT_CORE_MEMORY_MISUSE_HPP
#define DRIFT_CORE_MEMORY_MISUSE_HPP

namespace drift {
namespace core {
namespace memory {

/// What a checked build does with a misuse of the memory module (the Owner, 2026-12-01: misuse aborts with a message
/// in checked builds, noexcept is kept): a row, offset, id, node, mark, alignment or operand the caller got wrong. It
/// prints the type and operation and what was wrong, and aborts. In a coverage build, one with DRIFT_MEMORY_COVERAGE, it
/// writes the profile first, so a death test's child keeps its counts (w2:p23). Not for: limits and exhausted memory,
/// which throw.
class Misuse {
 public:
#ifdef DRIFT_MEMORY_CHECKS
  static constexpr bool kChecked = true;
#else
  static constexpr bool kChecked = false;
#endif

  /// Checks a precondition in a checked build; nothing in Release, where the condition is not even needed.
  static void expect(bool holds, const char* where, const char* what) noexcept {
    if constexpr (kChecked) {
      if (!holds) {
        stop(where, what);
      }
    } else {
      static_cast<void>(holds);
      static_cast<void>(where);
      static_cast<void>(what);
    }
  }
  [[noreturn]] static void stop(const char* where, const char* what) noexcept;
};

}  // namespace memory
}  // namespace core
}  // namespace drift


#endif  // DRIFT_CORE_MEMORY_MISUSE_HPP
