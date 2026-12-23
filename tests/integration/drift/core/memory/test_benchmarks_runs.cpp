// The memory module's benchmarks as tests (the constraint on constant time; catalogue CI4, M9, TH5): exact counts,
// never times where a count can say it. They run in a plain Release build (ctest label 'benchmark'); a checked or
// sanitizer build skips them, its checks and interceptors being what the counts would measure.
// @verifies VER-00638-1
#include <gtest/gtest.h>

#include <cstdint>
#include <cstdlib>
#include <memory_resource>
#include <new>
#include <string>
#include <vector>

#include "Budget.hpp"
#include "drift/core/memory/Arena.hpp"
#include "drift/core/memory/Bitset.hpp"
#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Csr.hpp"
#include "drift/core/memory/Misuse.hpp"
#include "drift/core/memory/Region.hpp"
#include "drift/core/memory/Strings.hpp"

using namespace drift::core::memory;

// every allocation this binary makes, counted: the system allocations of a load. Replaced only in the builds whose
// counts are read (a plain Release build): a checked or sanitizer build keeps the library's own operator new.
namespace {
std::size_t allocations = 0;
}  // namespace
#ifndef DRIFT_MEMORY_CHECKS
#ifndef __SANITIZE_ADDRESS__
void* operator new(std::size_t bytes) {
  ++allocations;
  if (void* p = std::malloc(bytes ? bytes : 1)) {
    return p;
  }
  throw std::bad_alloc();
}
void* operator new(std::size_t bytes, const std::nothrow_t&) noexcept {
  ++allocations;
  return std::malloc(bytes ? bytes : 1);
}
void* operator new(std::size_t bytes, std::align_val_t alignment) {
  ++allocations;
  const std::size_t a = static_cast<std::size_t>(alignment);
#ifdef _WIN32
  if (void* p = _aligned_malloc(bytes ? bytes : 1, a)) {  // Windows has no aligned_alloc; freed by _aligned_free
#else
  if (void* p = std::aligned_alloc(a, (bytes + a - 1) / a * a)) {
#endif
    return p;
  }
  throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, const std::nothrow_t&) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
#ifdef _WIN32
void operator delete(void* p, std::align_val_t) noexcept { _aligned_free(p); }
void operator delete(void* p, std::size_t, std::align_val_t) noexcept { _aligned_free(p); }
#else
void operator delete(void* p, std::align_val_t) noexcept { std::free(p); }
void operator delete(void* p, std::size_t, std::align_val_t) noexcept { std::free(p); }
#endif
#endif
#endif

namespace {
bool counting() { return !Misuse::kChecked; }

// a workload: a workspace's names, its entities' columns, a relation, a kind set, and scratch on an arena
struct Load {
  Strings names{1, 1};
  Column<std::uint32_t> kind, parent, from, to;
  Csr relation;
  Bitset classes;
  Arena scratch{256};

  void run(std::uint32_t entities) {
    names.reset();
    kind.reset();
    parent.reset();
    from.reset();
    to.reset();
    scratch.reset();
    for (std::uint32_t e = 0; e < entities; ++e) {
      names.intern("ws@p" + std::to_string(e / 10) + "::C" + std::to_string(e));
      kind.push(e % 7);
      parent.push(e / 10);
      if (e > 0) {
        from.push(e);
        to.push(e - 1);
      }
    }
    relation.build(entities, from, to);
    classes.resize(entities);
    for (std::uint32_t e = 0; e < entities; e += 7) classes.set(e);
    std::pmr::vector<std::uint32_t> walk(&scratch);
    for (std::uint32_t e = 0; e < entities; ++e) walk.push_back(e);
  }
};
}  // namespace

TEST(TestBenchmarksRuns, ASecondLoadOfTheSameWorkloadAllocatesNothing) {
  if (!counting()) GTEST_SKIP() << "counts are taken in a plain Release build";
  for (std::uint32_t entities : {3200u, 20000u}) {
    Load load;
    load.run(entities);  // the first load grows every block
    // the texts the second load interns are std::strings: counted apart, so the module's own count is what remains
    const std::size_t before = allocations;
    for (std::uint32_t e = 0; e < entities; ++e) {
      const std::string a = "ws@p" + std::to_string(e / 10);
      const std::string b = a + "::C" + std::to_string(e);
      static_cast<void>(b);
    }
    const std::size_t texts = allocations - before;
    const std::size_t start = allocations;
    load.run(entities);  // the second load, the same work
    EXPECT_EQ(allocations - start, texts) << entities << " entities: the module allocated on a reload";
  }
}

/// What the counters of 4096 chunks may cost against one chunk's, counted (was twenty times the time, plus 10 ms): both
/// counted 2,800,037 instructions (DDEV-1655); a walk over the chunks would be thousands of times more.
constexpr std::uint64_t kSameCountersPercent = 120;

TEST(TestBenchmarksRuns, EveryCounterIsKeptWithoutAWalk) {
  if (!counting()) GTEST_SKIP() << "measured in a plain Release build";
  // an arena of one chunk and one of 4096 chunks answer their counters with the same instructions: no walk over the
  // chunks (counted, not timed, DDEV-1655: two timings on a busy runner do not share its load)
  std::string skipped;
  const auto perCall = [&skipped](Arena& arena) {
    std::size_t sum = 0;
    // read through a volatile pointer: each call is made, where the inline counters let a compiler fold the loop into
    // one multiplication (43 instructions for 200,000 calls, counted; the timing never showed it)
    Arena* volatile through = &arena;
    const drift::core::test::BudgetCount c = drift::core::test::Budget::count([&] {
      for (int i = 0; i < 200000; ++i) sum += through->inUse() + through->highWater() + through->chunks();
    });
    EXPECT_NE(sum, 0u);
    EXPECT_LT(c.seconds, drift::core::test::Budget::kHangSeconds) << "the counters hung: " << c.seconds << " s";
    skipped = drift::core::test::Budget::whyNot(c);
    return c.instructions;
  };
  Arena small(256);
  static_cast<void>(small.allocate(8, 8));
  Arena many(256);
  for (int i = 0; i < 4096; ++i) static_cast<void>(many.allocate(300, 8));  // a chunk each, past the first ones
  EXPECT_GE(many.chunks(), 12u);
  const auto one = perCall(small);
  const auto lots = perCall(many);
  if (!skipped.empty()) GTEST_SKIP() << skipped;
  RecordProperty("instructions", std::to_string(lots) + " / " + std::to_string(one));
  EXPECT_LT(100 * lots, kSameCountersPercent * one) << "a counter walked the chunks: " << lots << " instructions against " << one;
}

// @verifies VER-00642-1
TEST(TestBenchmarksRuns, ReleaseHotReadsCarryNoCheck) {
  if (!counting()) GTEST_SKIP() << "a checked build carries its checks";
  EXPECT_FALSE(Misuse::kChecked);  // the checks compile out of this build
  Misuse::expect(false, "TestBenchmarksRuns", "unchecked here");  // does nothing in Release
  SUCCEED();
}
