// Misuse: what a checked build does with a misuse of the memory module.
#include <gtest/gtest.h>

#include "drift/core/memory/Misuse.hpp"
#include "memory_test_build.hpp"

using drift::core::memory::Misuse;

TEST(TestMisuse, AHeldPreconditionDoesNothing) {
  Misuse::expect(true, "Test::op", "never said");
  SUCCEED();
}

TEST(TestMisuse, ABrokenPreconditionStopsWithWhereAndWhatInACheckedBuild) {
  DRIFT_EXPECT_MISUSE_ABORTS(Misuse::expect(false, "Test::op", "what was wrong"));
  EXPECT_EQ(Misuse::kChecked, DRIFT_TEST_CHECKED_BUILD == 1);
}

TEST(TestMisuse, ABrokenPreconditionIsUncheckedInRelease) {
  if (DRIFT_TEST_CHECKED_BUILD) GTEST_SKIP() << "a checked build stops on it";
  Misuse::expect(false, "Test::op", "unchecked");
  SUCCEED();
}

TEST(TestMisuse, StopAlwaysAbortsWithItsMessage) {
  EXPECT_DEATH(Misuse::stop("Test::op", "what was wrong"), "drift::core::memory misuse: Test::op: what was wrong");
}
