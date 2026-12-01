// Poison: given-back bytes poisoned under AddressSanitizer, nothing elsewhere.
#include <gtest/gtest.h>

#include <cstdint>

#include "drift/core/memory/Poison.hpp"
#include "memory_test_build.hpp"

using drift::core::memory::Poison;

TEST(TestPoison, PoisonedBytesAreReportedUnderAsanAndClearedBytesRead) {
  alignas(64) static std::uint64_t words[16] = {};
  Poison::bytes(words, sizeof words);
  if (DRIFT_TEST_ASAN) EXPECT_DEATH(static_cast<void>(*static_cast<volatile std::uint64_t*>(&words[3])), "use-after-poison");
  Poison::clear(words, sizeof words);
  words[3] = 7;
  EXPECT_EQ(words[3], 7u);
}
