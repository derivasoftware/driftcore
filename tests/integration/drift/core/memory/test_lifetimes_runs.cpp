// The memory module's handles across the operations that may invalidate them: one test per row of the invalidation
// table at the head of design/ds/memory.ds (CST-00058-1, VER-00637-1; catalogue L1-L21), plus moved-from objects
// (CST-00055-1), ownership (CST-00054-1) and the Arena's identity. Names as the design gives them (DS-741).
//
// Each cell is used as the table says. V: the handle names what it named. R: the handle is valid but may name other
// data: read before anything reuses the bytes, a checked build stops an offset (misuse) and an ASan build reports a
// pointer (poisoned); after a reuse it names the new data. X: invalid: a pointer read is a use after free under
// ASan, an offset or a mark is a misuse in a checked build, a container's free stops a checked build.
// This file holds the Region (P, O, M) and Arena (C, M) cells (w2:pS); Column, Strings, Csr and Bitset add theirs,
// and the W column (views), where each test says so (w2:p24).
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <list>
#include <memory>
#include <memory_resource>
#include <new>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../../../unit/drift/core/memory/memory_test_build.hpp"
#include "../../../../unit/drift/core/memory/memory_test_seam.hpp"
#include "drift/core/memory/Arena.hpp"
#include "drift/core/memory/Region.hpp"
#include "drift/core/memory/Rewind.hpp"

using namespace drift::core::memory;
using drift::core::memory::testing::Seam;

namespace {
// the checks of one cell that need a build of their own; neither skips the rest of the test
#define DRIFT_IN_A_CHECKED_BUILD_STOPS(statement, says) \
  do {                                                 \
    if (DRIFT_TEST_CHECKED_BUILD) EXPECT_DEATH(statement, says); \
  } while (0)
#define DRIFT_UNDER_ASAN_REPORTS(statement, report) \
  do {                                             \
    if (DRIFT_TEST_ASAN) EXPECT_DEATH(statement, report); \
  } while (0)

// a read the optimiser keeps: what a handle is used for
std::uint32_t read(const std::uint32_t* p) { return *static_cast<const volatile std::uint32_t*>(p); }

// a region holding 4 values, a mark after them, then 4 more: the handles the rows hold
struct Held {
  Held() : region(64) {
    low = region.allocate<std::uint32_t>(4);
    for (std::uint32_t i = 0; i < 4; ++i) region.at(low)[i] = 10 + i;
    mark = region.mark();
    high = region.allocate<std::uint32_t>(4);
    for (std::uint32_t i = 0; i < 4; ++i) region.at(high)[i] = 20 + i;
    lowPointer = region.at(low);
    highPointer = region.at(high);
  }
  Region region;
  Offset<std::uint32_t> low, high;
  std::uint32_t mark;
  std::uint32_t* lowPointer;
  std::uint32_t* highPointer;
};
}  // namespace

// AllocateThatRelocates: P X, O V, M V
TEST(TestLifetimesRuns, AllocateThatRelocates) {
  Held h;  // 32 of 64 bytes
  const std::size_t relocations = h.region.relocations();
  h.region.allocate<std::uint64_t>(100);  // past the block: it moves
  ASSERT_EQ(h.region.relocations(), relocations + 1);
  EXPECT_EQ(h.region.at(h.low)[3], 13u);   // O: the same values
  EXPECT_EQ(h.region.at(h.high)[0], 20u);
  EXPECT_NE(h.region.at(h.low), h.lowPointer);
  h.region.rewind(h.mark);  // M: the mark still names where the region stood
  EXPECT_EQ(h.region.used(), h.mark);
  DRIFT_UNDER_ASAN_REPORTS(read(h.lowPointer), "heap-use-after-free");  // P: the old block is gone
  // w2:p24: Column push/append past capacity, Strings intern/absorb, Csr build, Bitset resize (P, O, W)
}

// AllocateThatFits: P V, O V, C V, M V
TEST(TestLifetimesRuns, AllocateThatFits) {
  Held h;
  h.region.allocate<std::uint32_t>(4);  // 48 of 64: it fits
  EXPECT_EQ(h.region.at(h.low), h.lowPointer);
  EXPECT_EQ(read(h.lowPointer), 10u);
  EXPECT_EQ(read(h.highPointer + 3), 23u);
  EXPECT_EQ(h.region.at(h.high)[1], 21u);
  h.region.rewind(h.mark);
  EXPECT_EQ(h.region.used(), h.mark);

  Arena arena(4096);
  std::pmr::vector<int> kept({1, 2, 3}, &arena);
  const int* into = kept.data();
  const ArenaMark mark = arena.mark();
  std::pmr::list<int> more({4, 5}, &arena);  // fits in the chunk
  EXPECT_EQ(kept.data(), into);  // C
  EXPECT_EQ(into[2], 3);
  arena.rewind(arena.mark());
  EXPECT_EQ(arena.mark().chunk, 0u);
  static_cast<void>(mark);
  // w2:p24: a find (Strings::find, Csr targets, Bitset test) invalidates nothing (P, O, W)
}

// ArenaNewChunk: C V, M V
TEST(TestLifetimesRuns, ArenaNewChunk) {
  Arena arena(256);
  std::pmr::vector<int> kept({1, 2, 3}, &arena);
  kept.reserve(8);
  const int* into = kept.data();
  const ArenaMark mark = arena.mark();
  ArenaRewind step(arena);  // declared before what it covers
  std::pmr::vector<char> large(4000, 'x', &arena);  // a chunk of its own
  ASSERT_GE(arena.chunks(), 2u);
  EXPECT_EQ(kept.data(), into);  // Arena memory never moves
  EXPECT_EQ(into[2], 3);
  kept.push_back(4);  // and the container still works in place
  EXPECT_EQ(kept.data(), into);
  EXPECT_EQ(mark.chunk, 0u);  // the mark still names chunk 0, where the step will return
}

// RewindAtOrBelow: P R, O R, C X, M X (for handles at or past the mark, and marks after it)
TEST(TestLifetimesRuns, RewindAtOrBelow) {
  Held h;
  const std::uint32_t later = h.region.mark();
  h.region.rewind(h.mark);
  DRIFT_IN_A_CHECKED_BUILD_STOPS(h.region.at(h.high), "Region.*at");          // O, before a reuse
  DRIFT_UNDER_ASAN_REPORTS(read(h.highPointer), "use-after-poison");           // P, before a reuse
  DRIFT_IN_A_CHECKED_BUILD_STOPS(h.region.rewind(later), "Region.*rewind");  // M after it: X
  EXPECT_EQ(h.region.at(h.low)[3], 13u);  // below the mark: untouched
  const Offset<std::uint32_t> again = h.region.allocate<std::uint32_t>(4);  // the bytes reused
  ASSERT_EQ(again.bytes, h.high.bytes);
  EXPECT_EQ(h.region.at(h.high)[0], 0u);  // O: valid again, other data (zero-filled)
  EXPECT_EQ(read(h.highPointer), 0u);     // P: the same

  const auto aContainerPastTheMark = [] {
    Arena arena(1024);
    const ArenaMark mark = arena.mark();
    std::optional<std::pmr::vector<int>> past;
    past.emplace(100, 1, &arena);
    arena.rewind(mark);
    past.reset();  // C: X
  };
  DRIFT_IN_A_CHECKED_BUILD_STOPS(aContainerPastTheMark(), "Arena.*deallocate");
  Arena arena(256);
  const ArenaMark base = arena.mark();
  static_cast<void>(arena.allocate(100, 8));
  const ArenaMark after = arena.mark();
  arena.rewind(base);
  DRIFT_IN_A_CHECKED_BUILD_STOPS(arena.rewind(after), "Arena.*rewind");  // M after it: X
  // w2:p24: Column truncate, Strings and Csr rewinds (P, O, W)
}

// RewindAbove: P V, O V, C V, M V (everything before the mark is untouched)
TEST(TestLifetimesRuns, RewindAbove) {
  Held h;
  const std::uint32_t top = h.region.mark();
  h.region.allocate<std::uint32_t>(2);
  h.region.rewind(top);  // a mark above every handle held
  EXPECT_EQ(read(h.lowPointer + 1), 11u);
  EXPECT_EQ(read(h.highPointer + 2), 22u);
  EXPECT_EQ(h.region.at(h.high)[3], 23u);
  h.region.rewind(h.mark);  // an earlier mark is still valid
  EXPECT_EQ(h.region.used(), h.mark);

  Arena arena(256);
  std::pmr::vector<int> kept({1, 2, 3}, &arena);
  kept.reserve(16);
  const ArenaMark before = arena.mark();
  static_cast<void>(arena.allocate(1000, 8));  // another chunk
  const ArenaMark top2 = arena.mark();
  static_cast<void>(arena.allocate(10, 8));
  arena.rewind(top2);
  kept.push_back(4);  // C: still its own
  EXPECT_EQ(kept[3], 4);
  arena.rewind(before);  // M: the earlier mark still valid
  EXPECT_EQ(arena.mark().chunk, before.chunk);
  EXPECT_EQ(arena.mark().used, before.used);
}

// Reset: P R, O R, C X, M X (the mark of zero stays valid)
TEST(TestLifetimesRuns, Reset) {
  Held h;
  const std::uint32_t top = h.region.mark();
  h.region.reset();
  DRIFT_IN_A_CHECKED_BUILD_STOPS(h.region.at(h.low), "Region.*at");
  DRIFT_UNDER_ASAN_REPORTS(read(h.lowPointer), "use-after-poison");
  DRIFT_IN_A_CHECKED_BUILD_STOPS(h.region.rewind(top), "Region.*rewind");
  h.region.rewind(0);  // the mark of zero
  EXPECT_EQ(h.region.used(), 0u);
  h.region.allocate<std::uint32_t>(4);
  EXPECT_EQ(h.region.at(h.low)[0], 0u);  // valid again, other data
  EXPECT_EQ(read(h.lowPointer), 0u);

  const auto aContainerAcrossAReset = [] {
    Arena arena(1024);
    std::optional<std::pmr::list<int>> list;
    list.emplace(std::initializer_list<int>{1, 2, 3}, &arena);
    arena.reset();
    list.reset();
  };
  DRIFT_IN_A_CHECKED_BUILD_STOPS(aContainerAcrossAReset(), "Arena.*deallocate");
  Arena arena(256);
  static_cast<void>(arena.allocate(100, 8));
  const ArenaMark taken = arena.mark();
  arena.reset();
  DRIFT_IN_A_CHECKED_BUILD_STOPS(arena.rewind(taken), "Arena.*rewind");
  arena.rewind(ArenaMark{0, 0});
  EXPECT_EQ(arena.inUse(), 0u);
}

// RegionTrim: P X, O V, M V (offsets below the use and marks stay)
TEST(TestLifetimesRuns, RegionTrim) {
  Held h;
  h.region.allocate<std::uint64_t>(200);  // grown
  h.region.rewind(h.mark + 16);           // the four high values kept
  std::uint32_t* const before = h.region.at(h.low);
  h.region.trim();
  ASSERT_EQ(h.region.capacity(), 64u);
  EXPECT_EQ(h.region.at(h.low)[2], 12u);   // O
  EXPECT_EQ(h.region.at(h.high)[1], 21u);
  h.region.rewind(h.mark);                 // M
  EXPECT_EQ(h.region.used(), h.mark);
  DRIFT_UNDER_ASAN_REPORTS(read(before), "heap-use-after-free");  // P: the block was replaced
}

// ArenaTrim: C X, M X (only with nothing in use: every chunk past the first goes)
TEST(TestLifetimesRuns, ArenaTrim) {
  const auto aContainerAcrossATrim = [] {
    Arena arena(256);
    std::optional<std::pmr::vector<char>> far;
    far.emplace(2000, 'x', &arena);  // in a later chunk
    arena.reset();
    arena.trim();
    far.reset();  // its chunk is gone
  };
  DRIFT_IN_A_CHECKED_BUILD_STOPS(aContainerAcrossATrim(), "Arena.*deallocate");
  Arena arena(256);
  static_cast<void>(arena.allocate(2000, 8));
  const ArenaMark inChunk1 = arena.mark();
  arena.reset();
  arena.trim();
  ASSERT_EQ(arena.chunks(), 1u);
  DRIFT_IN_A_CHECKED_BUILD_STOPS(arena.rewind(inChunk1), "Arena.*rewind");
  arena.rewind(ArenaMark{0, 0});  // the first chunk's start is still a place
  EXPECT_EQ(arena.inUse(), 0u);
}

// Copy: in the source P V, O V, M V; in the copy offsets and marks name the same
TEST(TestLifetimesRuns, Copy) {
  Held h;
  const Region copy(h.region);
  EXPECT_EQ(h.region.at(h.low), h.lowPointer);  // the source is untouched
  EXPECT_EQ(read(h.highPointer + 3), 23u);
  EXPECT_EQ(copy.at(h.low)[1], 11u);            // the copy: the same offsets name the same values
  EXPECT_EQ(copy.at(h.high)[2], 22u);
  EXPECT_NE(copy.at(h.low), h.lowPointer);      // in a block of its own
  Region again(copy);
  again.rewind(h.mark);                         // and the marks
  EXPECT_EQ(again.used(), h.mark);
  h.region.rewind(h.mark);
  EXPECT_EQ(h.region.used(), h.mark);
  Region assigned(16);
  assigned = copy;
  EXPECT_EQ(assigned.at(h.high)[0], 20u);
}

// Move: in the source P X, O X, M X; in the target P, O and M stay V (the block moves with it)
TEST(TestLifetimesRuns, Move) {
  Held h;
  const std::uint32_t later = h.region.mark();
  Region target(std::move(h.region));
  EXPECT_EQ(target.at(h.low), h.lowPointer);  // P: the same block
  EXPECT_EQ(read(h.highPointer + 1), 21u);
  EXPECT_EQ(target.at(h.high)[3], 23u);       // O
  target.rewind(h.mark);                      // M
  EXPECT_EQ(target.used(), h.mark);
  // NOLINTBEGIN(bugprone-use-after-move): the source's handles are what the row is about
  DRIFT_IN_A_CHECKED_BUILD_STOPS(h.region.at(h.low), "Region.*at");          // O: the source holds nothing
  DRIFT_IN_A_CHECKED_BUILD_STOPS(h.region.rewind(later), "Region.*rewind");  // M
  Region assigned(64);
  assigned = std::move(target);
  EXPECT_EQ(assigned.at(h.low), h.lowPointer);  // move-assignment too
  DRIFT_IN_A_CHECKED_BUILD_STOPS(target.at(h.low), "Region.*at");
  // NOLINTEND(bugprone-use-after-move)
  // w2:p24: Column, Strings, Csr and Bitset moves (P, O, W)
}

// Destroy: P X, O X, C X, M X
TEST(TestLifetimesRuns, Destroy) {
  std::uint32_t* pointer = nullptr;
  {
    Held h;
    pointer = h.lowPointer;
    EXPECT_EQ(read(pointer), 10u);
  }
  DRIFT_UNDER_ASAN_REPORTS(read(pointer), "heap-use-after-free");  // P

  const int* into = nullptr;
  {
    auto arena = std::make_unique<Arena>(256);
    std::pmr::vector<int> v({7, 8, 9}, arena.get());
    into = v.data();
    EXPECT_EQ(into[1], 8);
  }  // v goes first, then the arena (declared before it)
  DRIFT_UNDER_ASAN_REPORTS(static_cast<void>(*static_cast<const volatile int*>(into)), "heap-use-after-free");  // C
  // O and M name nothing once their object is gone: there is nothing left to use them on
}

// CST-00055-1: a moved-from Region behaves as a new one in every operation
TEST(TestLifetimesRuns, EveryOperationOnAMovedFromObjectBehavesAsOnANewOne) {
  const auto everything = [](Region& r) {  // every operation, and what it answered
    std::vector<std::size_t> answers;
    answers.push_back(r.used());
    answers.push_back(r.mark());
    r.rewind(0);
    r.reset();
    r.trim();
    answers.push_back(r.used());
    const Offset<std::uint32_t> a = r.allocate<std::uint32_t>(3);
    answers.push_back(a.bytes);
    r.at(a)[2] = 5;
    answers.push_back(r.at(a)[2]);
    answers.push_back(r.allocate<char>(0).valid());
    Region other(64);
    other.allocate<char>(7);
    answers.push_back(r.append(other));
    answers.push_back(r.append(r));
    answers.push_back(r.used());
    const Region copy(r);
    answers.push_back(copy == r);
    answers.push_back(r.mark());
    r.rewind(12);
    r.trim();
    answers.push_back(r.used());
    answers.push_back(r.at(a)[2]);
    return answers;
  };
  Region source(64);
  source.allocate<std::uint64_t>(30);
  Region moved(std::move(source));
  Region fresh(64);
  EXPECT_EQ(everything(source), everything(fresh));  // NOLINT(bugprone-use-after-move)
  EXPECT_TRUE(source == fresh);
  Region assignedFrom(64);
  assignedFrom.allocate<char>(9);
  Region target(64);
  target = std::move(assignedFrom);
  Region fresh2(64);
  EXPECT_EQ(everything(assignedFrom), everything(fresh2));  // NOLINT(bugprone-use-after-move)
  // w2:p24: Column, Strings, Csr and Bitset moved from
}

// CST-00054-1: each object frees only the blocks it took, also on the failure paths; LeakSanitizer and valgrind
// memcheck report a leak, a double free or an invalid free of this binary
TEST(TestLifetimesRuns, EveryTypeFreesOnlyWhatItTookAndLeaksNothing) {
  {
    std::vector<Region> regions;
    for (std::size_t i = 0; i < 20; ++i) {
      regions.emplace_back(16 * i);
      regions.back().allocate<std::uint64_t>(i * 13);
      if (i % 3 == 0) regions.back().trim();
    }
    Region whole(64);
    for (const Region& r : regions) whole.append(r);
    whole.append(whole);
    std::vector<Region> copies(regions.begin(), regions.end());  // copies take blocks of their own
    std::vector<Region> moved;
    for (Region& r : copies) moved.push_back(std::move(r));      // moves hand theirs over
    for (Region& r : copies) r.allocate<char>(3);                // moved-from ones take new ones
    moved[3] = moved[4];
    moved[5] = std::move(moved[6]);
  }
  {
    Arena arena(256);
    for (int round = 0; round < 3; ++round) {
      {
        std::pmr::vector<std::uint64_t> rows(&arena);
        for (std::uint64_t i = 0; i < 3000; ++i) rows.push_back(i);
      }
      static_cast<void>(arena.allocate(1 << 16, 64));
      arena.reset();
      if (round == 1) arena.trim();
    }
  }
  if (DRIFT_TEST_SEAM) {  // the failure paths free what they took before the failure
    Seam seam;
    Region region(64);
    region.allocate<char>(64);
    Region part(64);
    part.allocate<char>(100);
    for (std::size_t nth = 1; nth <= 2; ++nth) {
      seam.failAt(nth);
      try {
        region.append(region);
      } catch (const std::bad_alloc&) {
      }
      seam.failAt(nth);
      try {
        Region copy(part);
        copy.allocate<char>(1000);
      } catch (const std::bad_alloc&) {
      }
    }
    Arena arena(256);
    seam.failAt(1);
    try {
      static_cast<void>(arena.allocate(5000, 8));
    } catch (const std::bad_alloc&) {
    }
  }
  SUCCEED();  // the verdict is the sanitizer's, at the end of the run
  // w2:p24: Column, Strings, Csr and Bitset, each through its operations and failure paths
}

// CST-00053-1 and the table's Move row: an Arena is never copied nor moved, since its containers point at it
TEST(TestLifetimesRuns, AnArenaIsNeitherCopiedNorMoved) {
  static_assert(!std::is_copy_constructible<Arena>::value, "not copied");
  static_assert(!std::is_copy_assignable<Arena>::value, "not copy-assigned");
  static_assert(!std::is_move_constructible<Arena>::value, "not moved");
  static_assert(!std::is_move_assignable<Arena>::value, "not move-assigned");
  static_assert(!std::is_copy_constructible<ArenaRewind>::value && !std::is_move_constructible<ArenaRewind>::value,
                "a guard names one arena, once");
  static_assert(!std::is_copy_constructible<RegionRewind>::value && !std::is_move_constructible<RegionRewind>::value,
                "a guard names one region, once");
  Arena arena(256);
  std::pmr::vector<int> v({1}, &arena);
  EXPECT_EQ(v.get_allocator().resource(), &arena);  // a container keeps the arena's address
}
