// The memory module in the uses it is for (DS-708): a backtracking search whose bindings are undone, not copied;
// a run after another reusing what the first grew; a table of plain rows that grows and keeps its offsets.
#include <gtest/gtest.h>

#include <cstdint>
#include <memory_resource>
#include <vector>

#include "drift/core/memory/Arena.hpp"
#include "drift/core/memory/Region.hpp"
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

TEST(TestMemoryRuns, ABacktrackingSearchUndoesItsBindingsAndKeepsItsAnswersInOrder) {
  Arena arena(4096);
  std::pmr::vector<int> bound(&arena);
  std::vector<std::vector<int>> answers;
  search(arena, {{1, 2}, {3, 4}, {5}}, 0, bound, answers);
  const std::vector<std::vector<int>> expected = {{1, 3, 5}, {1, 4, 5}, {2, 3, 5}, {2, 4, 5}};
  EXPECT_EQ(answers, expected);
  EXPECT_EQ(arena.inUse(), 0u);  // every step was undone
}

TEST(TestMemoryRuns, ASecondRunReusesWhatTheFirstGrewAndAllocatesNoNewChunk) {
  Arena arena(512);
  for (int run = 0; run < 3; ++run) {
    std::pmr::vector<std::uint64_t> rows(&arena);
    for (std::uint64_t i = 0; i < 2000; ++i) rows.push_back(i);
    EXPECT_EQ(rows.back(), 1999u);
    if (run == 0) EXPECT_GT(arena.chunks(), 1u);
    const std::size_t chunks = arena.chunks();
    arena.reset();
    if (run > 0) EXPECT_EQ(arena.chunks(), chunks);  // reset, not free: the same chunks serve the next run
  }
  EXPECT_GT(arena.highWater(), 2000u * sizeof(std::uint64_t));  // the next run's estimate
}

TEST(TestMemoryRuns, ATableOfPlainRowsGrowsAsOneBlockAndKeepsItsOffsets) {
  struct Row {  // plain data: ids and offsets, no pointer, no string
    std::uint32_t id;
    std::uint32_t kind;
    Offset<std::uint32_t> targets;
    std::uint32_t count;
  };
  Region region(128);
  std::vector<Offset<Row>> rows;
  for (std::uint32_t i = 0; i < 500; ++i) {
    const Offset<Row> row = region.allocate<Row>();
    const Offset<std::uint32_t> targets = region.allocate<std::uint32_t>(2);
    *region.at(row) = Row{i, i % 7, targets, 2};
    region.at(targets)[0] = i;
    region.at(targets)[1] = i + 1;
    rows.push_back(row);
  }
  EXPECT_GE(region.relocations(), 1u);
  for (std::uint32_t i = 0; i < 500; ++i) {
    const Row& row = *region.at(rows[i]);
    EXPECT_EQ(row.id, i);
    EXPECT_EQ(region.at(row.targets)[1], i + 1);
  }
  const Region copy = [&] { return std::move(region); }();  // one block: moved or copied as is
  EXPECT_EQ(copy.at(rows[499])->id, 499u);
}

TEST(TestMemoryRuns, ARegionAlignsEachValueAndARewoundStepIsHandedOutAgain) {
  Region region(64);
  region.allocate<char>(3);
  const Offset<std::uint64_t> wide = region.allocate<std::uint64_t>();
  EXPECT_EQ(wide.bytes % alignof(std::uint64_t), 0u);
  std::uint32_t again = 0;
  {
    RegionRewind step(region);
    again = region.allocate<std::uint32_t>(16).bytes;
  }
  EXPECT_EQ(region.allocate<std::uint32_t>(16).bytes, again);  // the step was undone: its place is free again
  EXPECT_THROW(region.rewind(region.used() + 8), std::logic_error);
}

TEST(TestMemoryRuns, ARegionResetForTheNextRunKeepsItsBlockAndReportsItsHighWater) {
  Region region(64);
  region.allocate<std::uint64_t>(1000);
  const std::size_t capacity = region.capacity();
  const std::size_t high = region.highWater();
  region.reset();
  EXPECT_EQ(region.used(), 0u);
  EXPECT_EQ(region.capacity(), capacity);
  Region next(high);  // the next run, sized from the last high water, never grows
  next.allocate<std::uint64_t>(1000);
  EXPECT_EQ(next.relocations(), 0u);
}

TEST(TestMemoryRuns, AnArenaGrowsByChunksWithoutMovingWhatItGaveAndTrimsBackToOne) {
  Arena arena(256);
  std::pmr::vector<int> first(&arena);
  first.reserve(10);
  for (int i = 0; i < 10; ++i) first.push_back(i);
  const int* where = first.data();
  std::pmr::vector<char> big(4096, 'x', &arena);  // larger than the first chunk
  EXPECT_GE(arena.chunks(), 2u);
  EXPECT_EQ(first.data(), where);
  EXPECT_EQ(first[9], 9);
  first.clear();
  first.shrink_to_fit();
  big.clear();
  big.shrink_to_fit();
  arena.reset();
  arena.trim();
  EXPECT_EQ(arena.chunks(), 1u);
}

TEST(TestMemoryRuns, AnArenaGivesBackAStepAndServesOnlyContainersOfItsOwn) {
  Arena arena(1024), other(1024);
  std::pmr::vector<int> kept({1, 2, 3}, &arena);
  const std::size_t before = arena.inUse();
  {
    ArenaRewind step(arena);
    std::pmr::vector<int> scratch(100, 7, &arena);
    EXPECT_GT(arena.inUse(), before);
  }
  EXPECT_EQ(arena.inUse(), before);
  EXPECT_TRUE(arena.is_equal(arena));
  EXPECT_FALSE(arena.is_equal(other));
}
