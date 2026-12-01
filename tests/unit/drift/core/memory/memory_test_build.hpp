// What the build the memory tests run in can check (MEMORY-MODULE-BRIEF; the Owner's D1/D2, 2026-12-01):
// - a misuse (a row, node or id past the size, a set of another size, ...) aborts with a message in a checked build
//   (DRIFT_MEMORY_CHECKS) and is not checked in Release: its tests are death tests, run only in a checked build;
// - a pointer or view used after the operation that invalidates it is a heap-use-after-free that only AddressSanitizer
//   sees: those tests are death tests run only under ASan (a plain build may read the freed bytes and pass).
#ifndef DRIFT_CORE_TESTS_MEMORY_TEST_BUILD_HPP
#define DRIFT_CORE_TESTS_MEMORY_TEST_BUILD_HPP

#if defined(DRIFT_MEMORY_CHECKS)
#define DRIFT_TEST_CHECKED_BUILD 1
#else
#define DRIFT_TEST_CHECKED_BUILD 0
#endif

#if defined(__SANITIZE_ADDRESS__)
#define DRIFT_TEST_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define DRIFT_TEST_ASAN 1
#endif
#endif
#ifndef DRIFT_TEST_ASAN
#define DRIFT_TEST_ASAN 0
#endif

// A misuse a checked build refuses: dies; elsewhere the test says why it does not run.
#define DRIFT_EXPECT_MISUSE_ABORTS(statement)                                \
  do {                                                                       \
    if (DRIFT_TEST_CHECKED_BUILD) {                                          \
      EXPECT_DEATH(statement, "");                                           \
    } else {                                                                 \
      GTEST_SKIP() << "a misuse is checked only when DRIFT_MEMORY_CHECKS is on"; \
    }                                                                        \
  } while (0)

// A handle used after the operation that invalidates it: ASan reports the read.
#define DRIFT_EXPECT_USE_AFTER_FREE(statement)                                \
  do {                                                                        \
    if (DRIFT_TEST_ASAN) {                                                    \
      EXPECT_DEATH(statement, "heap-use-after-free");                         \
    } else {                                                                  \
      GTEST_SKIP() << "a stale handle is seen only under AddressSanitizer";   \
    }                                                                         \
  } while (0)

#endif  // DRIFT_CORE_TESTS_MEMORY_TEST_BUILD_HPP
