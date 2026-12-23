// The Arena in the uses it is for (DS-708, DS-709, DS-741): one test per verification of design/ds/memory.ds,
// with the names it gives them; the titles cite MEMORY-TEST-CATALOGUE.md's ids.
// A misuse is a death test in a checked build (DRIFT_MEMORY_CHECKS), unchecked in Release (v2.2); an
// overflowing request and a failed chunk throw std::bad_alloc, each leaving the arena as it was (CST-00050-1).
// @verifies VER-00574-1
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <list>
#include <memory_resource>
#include <new>
#include <optional>
#include <type_traits>
#include <vector>

#include "../../../../unit/drift/core/memory/memory_test_build.hpp"
#include "../../../../unit/drift/core/memory/memory_test_seam.hpp"
#include "drift/core/memory/Arena.hpp"
#include "drift/core/memory/Rewind.hpp"

using namespace drift::core::memory;
using drift::core::memory::testing::Seam;

namespace {
// every way to pick one value per slot from `choices`, each step's bindings in a pmr vector on the arena, undone by
// rewinding instead of copying: a small model of a rule solver's search
void search(Arena& arena, const std::vector<std::vector<int>>& choices, std::size_t slot, std::pmr::vector<int>& bound,
            std::vector<std::vector<int>>& answers) {
  if (slot == choices.size()) {
    answers.emplace_back(bound.begin(), bound.end());
    return;
  }
  for (int value : choices[slot]) {
    ArenaRewind step(arena);  // declared before the containers it covers
    std::pmr::vector<int> next(bound, &arena);
    next.push_back(value);
    search(arena, choices, slot + 1, next, answers);
  }
}

// what a failed or refused request must leave as it was
struct Seen {
  explicit Seen(const Arena& a)
      : chunks(a.chunks()), inUse(a.inUse()), highWater(a.highWater()), allocations(a.allocations()),
        mark(a.mark()) {}
  std::size_t chunks, inUse, highWater, allocations;
  ArenaMark mark;
};
void expectAsSeen(const Arena& a, const Seen& seen) {
  EXPECT_EQ(a.chunks(), seen.chunks);
  EXPECT_EQ(a.inUse(), seen.inUse);
  EXPECT_EQ(a.highWater(), seen.highWater);
  EXPECT_EQ(a.allocations(), seen.allocations);
  EXPECT_EQ(a.mark().chunk, seen.mark.chunk);
  EXPECT_EQ(a.mark().used, seen.mark.used);
}

}  // namespace

// ---- the standard containers

// REQ-00348-2
// @verifies VER-00409-2
TEST(TestArenaRuns, TheStandardContainersRunOnTheArenaAlignedAsEachRequestAsks) {
  Arena arena(4096), other(4096);
  std::pmr::vector<std::uint64_t> wide({1, 2, 3}, &arena);
  std::pmr::vector<char> narrow(5, 'x', &arena);
  struct alignas(32) Block {
    char c[32];
  };
  std::pmr::vector<Block> blocks(2, &arena);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(wide.data()) % alignof(std::uint64_t), 0u);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(blocks.data()) % 32, 0u);
  EXPECT_EQ(wide[2], 3u);
  EXPECT_EQ(narrow[4], 'x');
  EXPECT_TRUE(arena.is_equal(arena));
  EXPECT_FALSE(arena.is_equal(other));  // a container on one arena never frees into another
  EXPECT_FALSE(arena.is_equal(*std::pmr::new_delete_resource()));
  static_assert(!std::is_copy_constructible<Arena>::value && !std::is_move_constructible<Arena>::value,
                "an arena is neither copied nor moved: its containers point at it");
}

// REQ-00355-1
// @verifies VER-00416-1
TEST(TestArenaRuns, AnArenaTakesItsEstimateFirstAndAFurtherChunkOnlyForWhatDoesNotFitWithoutMovingWhatItGave) {
  Arena arena(4096);
  std::pmr::vector<int> first(&arena);
  first.reserve(100);
  for (int i = 0; i < 100; ++i) first.push_back(i);
  EXPECT_EQ(arena.chunks(), 1u);  // it fitted in the estimate
  const int* where = first.data();
  std::pmr::vector<char> big(8192, 'x', &arena);  // it does not fit
  EXPECT_EQ(arena.chunks(), 2u);
  EXPECT_EQ(first.data(), where);
  EXPECT_EQ(first[99], 99);
}

// REQ-00359-2 (catalogue A2), REQ-00424-1
// @verifies VER-00424-1
TEST(TestArenaRuns, FreeingOneAllocationGivesNothingBackOnlyARewindAResetOrATrimDo) {
  Arena arena(4096);
  void* p = arena.allocate(256, 8);
  const std::size_t inUse = arena.inUse();
  const std::size_t allocations = arena.allocations();
  arena.deallocate(p, 256, 8);
  EXPECT_EQ(arena.inUse(), inUse);
  EXPECT_EQ(arena.allocations(), allocations);  // a deallocation is not counted either
  {
    std::pmr::vector<int> v(100, 1, &arena);
  }  // the vector freed its buffer: still in use until a rewind or reset
  EXPECT_GT(arena.inUse(), inUse);
  arena.reset();
  EXPECT_EQ(arena.inUse(), 0u);
}

// ---- requests: sizes and alignments

// REQ-00513-1
// @verifies VER-00573-1
TEST(TestArenaRuns, AZeroByteRequestIsServed) {
  Arena arena(256);
  void* atStart = arena.allocate(0, 8);  // at the start of a chunk
  EXPECT_NE(atStart, nullptr);
  arena.deallocate(atStart, 0, 8);
  static_cast<void>(arena.allocate(256, 1));  // the chunk filled to its end
  ASSERT_EQ(arena.chunks(), 1u);
  void* atEnd = arena.allocate(0, 1);  // at its end
  EXPECT_NE(atEnd, nullptr);
  EXPECT_EQ(arena.chunks(), 1u);  // served without a chunk of its own
  arena.deallocate(atEnd, 0, 1);
  arena.reset();
  void* afterReset = arena.allocate(0, 16);
  EXPECT_NE(afterReset, nullptr);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(afterReset) % 16, 0u);
  arena.deallocate(afterReset, 0, 16);
  std::pmr::vector<int> empty(&arena);
  empty.reserve(0);
  EXPECT_TRUE(empty.empty());
}

// REQ-00514-1 (catalogue AN3)
TEST(TestArenaRuns, EveryPowerOfTwoAlignmentUpTo4KiBIsHonoured) {
  Arena arena(8192);
  for (std::size_t alignment = 1; alignment <= 4096; alignment *= 2) {
    for (std::size_t offset = 0; offset < 130; ++offset) {  // every offset within a 64-byte chunk alignment, twice
      arena.reset();
      static_cast<void>(arena.allocate(offset, 1));
      void* p = arena.allocate(24, alignment);
      EXPECT_EQ(reinterpret_cast<std::uintptr_t>(p) % alignment, 0u) << alignment << " after " << offset;
    }
  }
  arena.reset();
  static_cast<void>(arena.allocate(8000, 1));  // too little left: the alignment is met in a chunk that fits
  void* p = arena.allocate(1024, 4096);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(p) % 4096, 0u);
  std::memset(p, 1, 1024);  // and all of it is the arena's (ASan)
}

// REQ-00514-1 (catalogue AN3): the padding an alignment needs is more than the chunk has left, on every run
TEST(TestArenaRuns, AnAlignmentWhosePaddingPassesTheChunkEndTakesANewChunk) {
  DRIFT_REQUIRE_SEAM();
  drift::core::memory::testing::Seam seam;
  seam.placeAt(64);  // the chunk starts 64 bytes past a 4 KiB boundary, whatever the heap does
  Arena arena(256);
  static_cast<void>(arena.allocate(248, 1));  // 8 bytes left, at 312 past the boundary
  void* p = arena.allocate(8, 4096);          // the padding to the next boundary, 3784 bytes, passes the chunk's end
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(p) % 4096, 0u);
  EXPECT_EQ(arena.chunks(), 2u);  // met in a new chunk
  EXPECT_EQ(arena.mark().chunk, 1u);
}

// REQ-00515-1 (catalogue AN4)
// @verifies VER-00575-1
TEST(TestArenaRuns, AnAlignmentThatIsNotAPowerOfTwoStopsInACheckedBuild) {
  Arena arena(256);
  // read at run time: Clang warns about a constant alignment that is no power of two
  volatile std::size_t three = 3, twentyFour = 24, eightKiB = 8192, none = 0;
  DRIFT_EXPECT_MISUSE_ABORTS(static_cast<void>(arena.allocate(8, three)));
  DRIFT_EXPECT_MISUSE_ABORTS(static_cast<void>(arena.allocate(8, twentyFour)));
  DRIFT_EXPECT_MISUSE_ABORTS(static_cast<void>(arena.allocate(8, eightKiB)));  // a power of two past 4 KiB
  DRIFT_EXPECT_MISUSE_ABORTS(static_cast<void>(arena.allocate(8, none)));      // no alignment at all
}

// REQ-00516-1 (catalogue LM4)
// @verifies VER-00576-1
TEST(TestArenaRuns, AnOverflowingRequestThrowsBadAllocAndChangesNothing) {
  Arena arena(256);
  static_cast<void>(arena.allocate(100, 8));
  const Seen seen(arena);
  volatile std::size_t largest = SIZE_MAX;  // read at run time: the compiler does not reject the size it cannot see
  for (std::size_t alignment = 1; alignment <= 4096; alignment *= 2) {
    EXPECT_THROW(static_cast<void>(arena.allocate(largest, alignment)), std::bad_alloc) << alignment;
    EXPECT_THROW(static_cast<void>(arena.allocate(largest - alignment + 1, alignment)), std::bad_alloc) << alignment;
    // a size whose sum with its alignment fits but whose new chunk, rounded up to 64, wraps
    EXPECT_THROW(static_cast<void>(arena.allocate(largest - alignment - 20, alignment)), std::bad_alloc) << alignment;
    expectAsSeen(arena, seen);
  }
  EXPECT_NE(arena.allocate(8, 8), nullptr);  // and it still serves
}

// REQ-00517-1 (catalogue E5, SE1)
// @verifies VER-00577-1
TEST(TestArenaRuns, AFailedChunkLeavesTheArenaAsItWas) {
  DRIFT_REQUIRE_SEAM();
  Seam seam;
  Arena arena(256);
  auto* live = static_cast<std::uint64_t*>(arena.allocate(200, 8));
  for (int i = 0; i < 25; ++i) live[i] = static_cast<std::uint64_t>(i);
  const Seen seen(arena);
  seam.failAt(1);
  EXPECT_THROW(static_cast<void>(arena.allocate(1000, 8)), std::bad_alloc);  // a regular chunk
  expectAsSeen(arena, seen);
  seam.failAt(1);
  EXPECT_THROW(static_cast<void>(arena.allocate(1 << 20, 8)), std::bad_alloc);  // a large one
  expectAsSeen(arena, seen);
  for (int i = 0; i < 25; ++i) EXPECT_EQ(live[i], static_cast<std::uint64_t>(i));
  EXPECT_NE(arena.allocate(1000, 8), nullptr);  // the source gives again: so does the arena
  EXPECT_EQ(arena.chunks(), 2u);
}

// ---- chunks

// REQ-00518-1
// @verifies VER-00578-1
TEST(TestArenaRuns, GrowthIsGeometricSoManyBytesTakeFewChunks) {
  Arena arena(1024);
  for (std::size_t bytes = 0; bytes < 100 * 1024; bytes += 100) static_cast<void>(arena.allocate(100, 8));
  // 1024 doubling holds a hundred times the estimate in 7 chunks (with the tails, 8); a fixed size would take 100
  EXPECT_LE(arena.chunks(), 8u);
  EXPECT_GE(arena.chunks(), 7u);
}

// REQ-00519-1 (catalogue LM5)
// @verifies VER-00579-1
TEST(TestArenaRuns, ALargeRequestTakesAChunkOfItsOwn) {
  Arena arena(256);
  auto* small = static_cast<char*>(arena.allocate(100, 8));
  small[99] = 'k';
  const std::size_t before = arena.chunks();
  void* large = arena.allocate(1 << 20, 8);  // far past the next regular size
  EXPECT_NE(large, nullptr);
  EXPECT_EQ(arena.chunks(), before + 1);
  std::memset(large, 1, 1 << 20);
  EXPECT_EQ(small[99], 'k');
  // the next regular size did not change: 8 000 bytes of small requests after it open chunks of the geometric sizes
  // (a few of them), where a next size grown from 1 MiB would hold them all in one
  for (int i = 0; i < 80; ++i) static_cast<void>(arena.allocate(100, 8));
  EXPECT_GE(arena.chunks(), before + 1 + 3);
}

// REQ-00520-1 (catalogue M7)
// @verifies VER-00580-1
TEST(TestArenaRuns, ANewChunkNeverShiftsTheChunksBeforeIt) {
  Arena arena(256);
  static_cast<void>(arena.allocate(200, 8));  // chunk 0: 256
  static_cast<void>(arena.allocate(400, 8));  // chunk 1: 512
  static_cast<void>(arena.allocate(900, 8));  // chunk 2: 1024
  ASSERT_EQ(arena.chunks(), 3u);
  arena.reset();
  void* inChunk2 = arena.allocate(800, 8);  // larger than chunk 1: chunk 0 and 1 are skipped, chunk 2 serves it
  EXPECT_EQ(arena.chunks(), 3u);
  const ArenaMark mark = arena.mark();
  EXPECT_EQ(mark.chunk, 2u);
  static_cast<void>(arena.allocate(3000, 8));  // fits none: a new chunk at the end, index 3
  EXPECT_EQ(arena.chunks(), 4u);
  EXPECT_EQ(arena.mark().chunk, 3u);
  arena.rewind(mark);  // the mark in chunk 2 still names chunk 2
  EXPECT_EQ(arena.mark().chunk, mark.chunk);
  EXPECT_EQ(arena.mark().used, mark.used);
  arena.rewind(ArenaMark{2, 0});
  EXPECT_EQ(arena.allocate(800, 8), inChunk2);  // the same chunk, the same bytes
  arena.reset();
  static_cast<void>(arena.allocate(100, 8));  // chunk 0 is the current one
  static_cast<void>(arena.allocate(8000, 8));  // fits none: at the end, index 4, not after chunk 0
  EXPECT_EQ(arena.chunks(), 5u);
  EXPECT_EQ(arena.mark().chunk, 4u);
  arena.rewind(ArenaMark{2, 0});  // chunk 2 is still chunk 2
  EXPECT_EQ(arena.allocate(800, 8), inChunk2);
}

// ---- marks and rewinds

// REQ-00521-1 (catalogue M1)
// @verifies VER-00581-1
TEST(TestArenaRuns, AMarkNamesTheChunkAndTheUse) {
  Arena arena(256);
  EXPECT_EQ(arena.mark().chunk, 0u);
  EXPECT_EQ(arena.mark().used, 0u);
  static_cast<void>(arena.allocate(100, 8));
  EXPECT_EQ(arena.mark().chunk, 0u);
  EXPECT_EQ(arena.mark().used, 100u);
  static_cast<void>(arena.allocate(200, 8));  // does not fit in what is left: chunk 1
  EXPECT_EQ(arena.mark().chunk, 1u);
  EXPECT_EQ(arena.mark().used, 200u);
  static_cast<void>(arena.allocate(1, 1));
  EXPECT_EQ(arena.mark().used, 201u);
  static_cast<void>(arena.allocate(8, 8));
  EXPECT_EQ(arena.mark().used, 216u);  // padded to the alignment asked
}

// REQ-00356-1
// @verifies VER-00417-1
TEST(TestArenaRuns, ARewindGivesBackWhatCameAfterTheMarkAndABacktrackingSearchKeepsItsAnswersInOrder) {
  Arena arena(4096);
  std::pmr::vector<int> bound(&arena);
  const std::size_t before = arena.inUse();
  std::vector<std::vector<int>> answers;
  search(arena, {{1, 2}, {3, 4}, {5}}, 0, bound, answers);
  const std::vector<std::vector<int>> expected = {{1, 3, 5}, {1, 4, 5}, {2, 3, 5}, {2, 4, 5}};
  EXPECT_EQ(answers, expected);
  EXPECT_EQ(arena.inUse(), before);  // every step was given back
  const ArenaMark mark = arena.mark();
  void* after = arena.allocate(128, 8);
  arena.rewind(mark);
  EXPECT_EQ(arena.allocate(128, 8), after);  // the same bytes again
}

// REQ-00522-1 (catalogue M1, M3)
// @verifies VER-00582-1
TEST(TestArenaRuns, NestedMarksRewindLastInFirstOutAcrossChunks) {
  Arena arena(256);
  const ArenaMark a = arena.mark();
  static_cast<void>(arena.allocate(200, 8));
  const ArenaMark b = arena.mark();
  static_cast<void>(arena.allocate(400, 8));  // a second chunk
  const ArenaMark c = arena.mark();
  static_cast<void>(arena.allocate(900, 8));  // a third
  ASSERT_EQ(arena.chunks(), 3u);
  arena.rewind(c);
  EXPECT_EQ(arena.inUse(), 600u);
  arena.rewind(c);  // twice to one mark is the same
  EXPECT_EQ(arena.inUse(), 600u);
  EXPECT_EQ(arena.mark().chunk, 1u);
  arena.rewind(b);
  EXPECT_EQ(arena.inUse(), 200u);
  EXPECT_EQ(arena.mark().chunk, 0u);
  arena.rewind(a);
  EXPECT_EQ(arena.inUse(), 0u);
  EXPECT_EQ(arena.chunks(), 3u);  // the chunks are kept for what comes next
}

// REQ-00523-1 (catalogue M2, M5)
// @verifies VER-00583-1
TEST(TestArenaRuns, AMarkAheadStopsInACheckedBuild) {
  Arena arena(256);
  const ArenaMark first = arena.mark();
  static_cast<void>(arena.allocate(100, 8));
  const ArenaMark second = arena.mark();
  arena.rewind(first);
  DRIFT_EXPECT_MISUSE_ABORTS(arena.rewind(second));  // out of order
  {  // a mark already rewound past stays ahead once the arena has moved on to a later chunk
    Arena moved(256);
    static_cast<void>(moved.allocate(50, 8));
    const ArenaMark low = moved.mark();
    static_cast<void>(moved.allocate(150, 8));
    const ArenaMark high = moved.mark();  // chunk 0, 200 bytes
    moved.rewind(low);
    static_cast<void>(moved.allocate(300, 8));  // chunk 0 left at 50: chunk 1
    ASSERT_EQ(moved.mark().chunk, 1u);
    DRIFT_EXPECT_MISUSE_ABORTS(moved.rewind(high));  // its chunk is behind, its use is not
  }
  static_cast<void>(arena.allocate(100, 8));
  static_cast<void>(arena.allocate(500, 8));
  static_cast<void>(arena.allocate(1000, 8));
  const ArenaMark inChunk2 = arena.mark();
  arena.reset();
  DRIFT_EXPECT_MISUSE_ABORTS(arena.rewind(inChunk2));  // from before a reset
  arena.trim();
  DRIFT_EXPECT_MISUSE_ABORTS(arena.rewind(inChunk2));  // naming a chunk a trim gave back
}

// REQ-00531-1
// @verifies VER-00591-1
TEST(TestArenaRuns, AScopedRewindReturnsTheArenaToItsMarkWhenTheScopeEnds) {
  Arena arena(256);
  std::pmr::vector<int> kept({1, 2, 3}, &arena);
  const std::size_t before = arena.inUse();
  {
    ArenaRewind outer(arena);
    std::pmr::vector<int> scratch(100, 7, &arena);  // past the first chunk
    const std::size_t middle = arena.inUse();
    {
      ArenaRewind inner(arena);
      std::pmr::list<int> more({4, 5, 6}, &arena);
      EXPECT_GT(arena.inUse(), middle);
    }
    EXPECT_EQ(arena.inUse(), middle);
  }
  EXPECT_EQ(arena.inUse(), before);
  EXPECT_EQ(kept[2], 3);
  static_assert(!std::is_copy_constructible<ArenaRewind>::value, "one guard, one mark");
  static_assert(std::is_nothrow_destructible<ArenaRewind>::value, "it rewinds in any unwinding");
}

// REQ-00525-1, VER-00632-1 (catalogue L10)
// @verifies VER-00585-1
// @verifies VER-00636-1
TEST(TestArenaRuns, AContainerThatOutlivesItsRewindStopsInACheckedBuild) {
  const auto aListOutlivesItsRewind = [] {
    Arena arena(1024);
    std::optional<std::pmr::list<int>> list;
    const ArenaMark mark = arena.mark();
    list.emplace(std::initializer_list<int>{1, 2, 3}, &arena);
    arena.rewind(mark);
    list.reset();  // frees nodes the rewind gave back
  };
  const auto aVectorGrownPastAMarkThenGrownAgain = [] {
    Arena arena(1024);
    std::pmr::vector<int> v(&arena);
    v.reserve(4);
    const ArenaMark mark = arena.mark();
    v.reserve(64);  // a buffer after the mark
    arena.rewind(mark);
    v.reserve(1024);  // frees it once the rewind gave it back
  };
  DRIFT_EXPECT_MISUSE_ABORTS(aListOutlivesItsRewind());
  DRIFT_EXPECT_MISUSE_ABORTS(aVectorGrownPastAMarkThenGrownAgain());
}

// REQ-00525-1, CST on arena containers (catalogue L21)
// @verifies VER-00585-1
TEST(TestArenaRuns, AGuardDeclaredAfterItsContainersStopsInACheckedBuild) {
  const auto aGuardAfterItsContainer = [] {
    Arena arena(1024);
    std::pmr::vector<int> v(&arena);
    ArenaRewind guard(arena);  // declared after v: it rewinds first, then v frees what it gave back
    v.assign(100, 1);
  };
  DRIFT_EXPECT_MISUSE_ABORTS(aGuardAfterItsContainer());
}

// ---- reset, trim and the counters

// REQ-00357-1 (catalogue M9, L12)
// @verifies VER-00418-1
TEST(TestArenaRuns, AResetArenaKeepsEveryChunkForTheNextRun) {
  Arena arena(512);
  std::size_t chunks = 0;
  for (int run = 0; run < 3; ++run) {
    {
      std::pmr::vector<std::uint64_t> rows(&arena);
      for (std::uint64_t i = 0; i < 2000; ++i) rows.push_back(i);
      EXPECT_EQ(rows.back(), 1999u);
    }
    if (run == 0) chunks = arena.chunks();
    EXPECT_EQ(arena.chunks(), chunks);  // later runs take no new chunk
    arena.reset();
    EXPECT_EQ(arena.inUse(), 0u);
    EXPECT_EQ(arena.mark().chunk, 0u);
  }
  EXPECT_GT(chunks, 1u);
}

// REQ-00358-1 (catalogue M8)
// @verifies VER-00419-1
TEST(TestArenaRuns, ATrimGivesBackEveryChunkPastTheFirst) {
  Arena arena(256);
  static_cast<void>(arena.allocate(1024, 8));
  static_cast<void>(arena.allocate(2048, 8));
  EXPECT_GE(arena.chunks(), 2u);
  arena.reset();
  arena.trim();
  EXPECT_EQ(arena.chunks(), 1u);
  EXPECT_NE(arena.allocate(64, 8), nullptr);  // and it still serves
  arena.reset();
  arena.trim();  // with one chunk: nothing to give back
  EXPECT_EQ(arena.chunks(), 1u);
  Arena fresh(256);
  fresh.trim();  // right after construction
  EXPECT_EQ(fresh.chunks(), 1u);
  static_cast<void>(arena.allocate(300, 8));  // the growth starts again from the estimate
  EXPECT_EQ(arena.chunks(), 2u);
}

// REQ-00524-1 (catalogue L13, M8)
// @verifies VER-00584-1
TEST(TestArenaRuns, ATrimWithMemoryInUseStopsInACheckedBuild) {
  Arena arena(256);
  static_cast<void>(arena.allocate(100, 8));
  static_cast<void>(arena.allocate(1000, 8));
  DRIFT_EXPECT_MISUSE_ABORTS(arena.trim());  // unchecked in Release (design v2.2): no outcome to test there
}

// REQ-00359-2
// @verifies VER-00420-2
TEST(TestArenaRuns, AnArenaReportsItsAllocationsBytesInUseAndHighWater) {
  Arena arena(4096);
  static_cast<void>(arena.allocate(100, 4));
  static_cast<void>(arena.allocate(200, 8));
  EXPECT_EQ(arena.allocations(), 2u);
  EXPECT_EQ(arena.inUse(), 304u);  // 100, padded to 104, and 200
  const std::size_t high = arena.highWater();
  EXPECT_EQ(high, arena.inUse());
  arena.reset();
  EXPECT_EQ(arena.inUse(), 0u);
  EXPECT_EQ(arena.highWater(), high);  // the next run's estimate survives the reset
  static_cast<void>(arena.allocate(10, 1));
  EXPECT_EQ(arena.highWater(), high);  // the most at once, not the sum
  EXPECT_EQ(arena.allocations(), 3u);
}

// REQ-00359-2 (catalogue A3)
// @verifies VER-00420-2
TEST(TestArenaRuns, TheUnusedTailOfAChunkIsNotInUse) {
  Arena arena(256);
  static_cast<void>(arena.allocate(200, 8));
  static_cast<void>(arena.allocate(100, 8));  // 56 bytes left: skipped, a new chunk
  ASSERT_EQ(arena.chunks(), 2u);
  EXPECT_EQ(arena.inUse(), 300u);  // not 256 + 100
  EXPECT_EQ(arena.highWater(), 300u);
  arena.reset();
  EXPECT_EQ(arena.inUse(), 0u);
  EXPECT_EQ(arena.highWater(), 300u);
  static_cast<void>(arena.allocate(250, 8));
  static_cast<void>(arena.allocate(100, 8));  // the same skip again, in the kept chunks
  EXPECT_EQ(arena.inUse(), 350u);
  EXPECT_EQ(arena.highWater(), 350u);
}
