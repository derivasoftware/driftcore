// Poison: given-back bytes poisoned under AddressSanitizer (GCC's and Clang's), nothing elsewhere.
#include <gtest/gtest.h>

#include <cstdint>
#include <memory>

#include "drift/core/memory/Poison.hpp"
#include "memory_test_build.hpp"

using drift::core::memory::Poison;

TEST(TestPoison, PoisonedBytesAreReportedUnderAsanAndClearedBytesRead) {
  // a heap block, as the module's blocks are
  const std::unique_ptr<std::uint64_t[]> words(new std::uint64_t[16]());
  Poison::bytes(words.get(), 16 * sizeof(std::uint64_t));
  if (DRIFT_TEST_ASAN) EXPECT_DEATH(static_cast<void>(*static_cast<volatile std::uint64_t*>(&words[3])), "use-after-poison");
  Poison::clear(words.get(), 16 * sizeof(std::uint64_t));
  words[3] = 7;
  EXPECT_EQ(words[3], 7u);
}
