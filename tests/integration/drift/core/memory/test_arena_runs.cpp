// The Arena in the uses it is for (DS-708, DS-709): one test per capability its requirements and constraints name.
#include <gtest/gtest.h>

#include <cstdint>
#include <memory_resource>
#include <vector>

#include "drift/core/memory/Arena.hpp"
#include "drift/core/memory/Rewind.hpp"

using namespace drift::core::memory;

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
    ArenaRewind step(arena);
    std::pmr::vector<int> next(bound, &arena);
    next.push_back(value);
    search(arena, choices, slot + 1, next, answers);
  }
}
}  // namespace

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
}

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
  }
  EXPECT_GT(chunks, 1u);
}

TEST(TestArenaRuns, ATrimGivesBackEveryChunkPastTheFirst) {
  Arena arena(256);
  static_cast<void>(arena.allocate(1024, 8));
  static_cast<void>(arena.allocate(2048, 8));
  EXPECT_GE(arena.chunks(), 2u);
  arena.reset();
  arena.trim();
  EXPECT_EQ(arena.chunks(), 1u);
  EXPECT_NE(arena.allocate(64, 8), nullptr);  // and it still serves
}

TEST(TestArenaRuns, AnArenaReportsItsAllocationsBytesInUseAndHighWater) {
  Arena arena(4096);
  static_cast<void>(arena.allocate(100, 4));
  static_cast<void>(arena.allocate(200, 8));
  EXPECT_EQ(arena.allocations(), 2u);
  EXPECT_GE(arena.inUse(), 300u);
  const std::size_t high = arena.highWater();
  EXPECT_EQ(high, arena.inUse());
  arena.reset();
  EXPECT_EQ(arena.inUse(), 0u);
  EXPECT_EQ(arena.highWater(), high);  // the next run's estimate survives the reset
}

TEST(TestArenaRuns, FreeingOneAllocationGivesNothingBackOnlyARewindAResetOrATrimDo) {
  Arena arena(4096);
  void* p = arena.allocate(256, 8);
  const std::size_t inUse = arena.inUse();
  arena.deallocate(p, 256, 8);
  EXPECT_EQ(arena.inUse(), inUse);
  {
    std::pmr::vector<int> v(100, 1, &arena);
  }  // the vector freed its buffer: still in use until a rewind or reset
  EXPECT_GT(arena.inUse(), inUse);
  arena.reset();
  EXPECT_EQ(arena.inUse(), 0u);
}

TEST(TestArenaRuns, AScopedRewindReturnsTheArenaToItsMarkWhenTheScopeEnds) {
  Arena arena(1024);
  std::pmr::vector<int> kept({1, 2, 3}, &arena);
  const std::size_t before = arena.inUse();
  {
    ArenaRewind step(arena);
    std::pmr::vector<int> scratch(100, 7, &arena);
    EXPECT_GT(arena.inUse(), before);
  }
  EXPECT_EQ(arena.inUse(), before);
  EXPECT_EQ(kept[2], 3);
}
