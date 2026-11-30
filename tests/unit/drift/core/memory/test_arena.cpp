// Arena: a std::pmr::memory_resource growing by chunks, rewound or reset instead of freed (DS-708).
#include <gtest/gtest.h>

#include <memory_resource>
#include <vector>

#include "drift/core/memory/Arena.hpp"

using drift::core::memory::Arena;
using drift::core::memory::ArenaMark;

TEST(TestArena, AnAllocationIsAlignedAsAsked) {
  Arena arena(1024);
  static_cast<void>(arena.allocate(3, 1));  // only the space it takes matters here
  void* p = arena.allocate(16, 16);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(p) % 16, 0u);
  EXPECT_EQ(arena.allocations(), 2u);
}

TEST(TestArena, WhatDoesNotFitTakesANewChunkAndWhatWasHandedOutStaysPut) {
  Arena arena(256);
  auto* first = static_cast<int*>(arena.allocate(sizeof(int) * 10, alignof(int)));
  for (int i = 0; i < 10; ++i) first[i] = i;
  static_cast<void>(arena.allocate(1024, 8));  // only the space it takes matters here  // larger than the first chunk
  EXPECT_EQ(arena.chunks(), 2u);
  for (int i = 0; i < 10; ++i) EXPECT_EQ(first[i], i);
}

TEST(TestArena, RewindGivesBackWhatCameAfterTheMark) {
  Arena arena(1024);
  static_cast<void>(arena.allocate(64, 8));  // only the space it takes matters here
  const ArenaMark mark = arena.mark();
  void* after = arena.allocate(128, 8);
  arena.rewind(mark);
  EXPECT_EQ(arena.allocate(128, 8), after);  // the same bytes again
}

TEST(TestArena, ResetKeepsEveryChunkForTheNextRun) {
  Arena arena(256);
  static_cast<void>(arena.allocate(200, 8));  // only the space it takes matters here
  static_cast<void>(arena.allocate(1024, 8));  // only the space it takes matters here
  ASSERT_EQ(arena.chunks(), 2u);
  arena.reset();
  EXPECT_EQ(arena.inUse(), 0u);
  static_cast<void>(arena.allocate(200, 8));  // only the space it takes matters here
  static_cast<void>(arena.allocate(1024, 8));  // only the space it takes matters here
  EXPECT_EQ(arena.chunks(), 2u);  // the second run took no new chunk
}

TEST(TestArena, TrimKeepsOnlyTheFirstChunk) {
  Arena arena(256);
  static_cast<void>(arena.allocate(1024, 8));  // only the space it takes matters here
  arena.reset();
  arena.trim();
  EXPECT_EQ(arena.chunks(), 1u);
}

TEST(TestArena, AnArenaIsEqualOnlyToItself) {
  Arena a(256), b(256);
  EXPECT_TRUE(a.is_equal(a));
  EXPECT_FALSE(a.is_equal(b));
}
