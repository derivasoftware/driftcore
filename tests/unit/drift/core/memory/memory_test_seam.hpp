// The block source's test seam, as the memory tests reach it (w2:pS, 2026-12-01). design/ds/memory.ds gives
// BlockSource a seam in DRIFT_MEMORY_TESTING builds (fail the Nth request, lower a type's reach) but no C++ names yet;
// every test reaches it through this header only, so the names the implementation settles change this file alone.
// The design (v2.2) took w2:pS's names: BlockSource::failAt, lowerReach, forceHash, taken, restore.
#ifndef DRIFT_CORE_TESTS_MEMORY_TEST_SEAM_HPP
#define DRIFT_CORE_TESTS_MEMORY_TEST_SEAM_HPP

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "drift/core/memory/BlockSource.hpp"

#if defined(DRIFT_MEMORY_TESTING)
#define DRIFT_TEST_SEAM 1
#else
#define DRIFT_TEST_SEAM 0
#endif

// a test that needs the seam skips in a build without it
#define DRIFT_REQUIRE_SEAM()                                                       \
  do {                                                                             \
    if (!DRIFT_TEST_SEAM) GTEST_SKIP() << "the block source's seam is built only " \
                                          "with DRIFT_MEMORY_TESTING";             \
  } while (0)

namespace drift::core::memory::testing {

// the seam for one test: whatever it sets is restored when it goes out of scope, a failure included
class Seam {
 public:
  Seam() = default;
  Seam(const Seam&) = delete;
  Seam& operator=(const Seam&) = delete;
#if defined(DRIFT_MEMORY_TESTING)
  ~Seam() { BlockSource::restore(); }
  // the nth block taken from now on fails with std::bad_alloc (1 = the next one; 0 = none)
  void failAt(std::size_t nth) { BlockSource::failAt(nth); }
  // a type's reach in bytes, lowered so a test reaches it without taking gigabytes
  void lowerReach(std::string_view type, std::size_t bytes) { BlockSource::lowerReach(type, bytes); }
  // every Strings text hashes to `hash`, so a test makes texts collide
  void forceHash(std::uint32_t hash) { BlockSource::forceHash(hash); }
  // the blocks taken so far, so a test counts the takes of one operation
  std::size_t taken() const { return BlockSource::taken(); }
  // every Strings text hashes to `hash`, so texts of one length are told apart by their bytes alone
  void forceHash(std::uint32_t hash) { BlockSource::forceHash(hash); }
#else
  void failAt(std::size_t) {}
  void lowerReach(std::string_view, std::size_t) {}
  void forceHash(std::uint32_t) {}
  std::size_t taken() const { return 0; }
  void forceHash(std::uint32_t) {}
#endif
};

}  // namespace drift::core::memory::testing

#endif  // DRIFT_CORE_TESTS_MEMORY_TEST_SEAM_HPP
