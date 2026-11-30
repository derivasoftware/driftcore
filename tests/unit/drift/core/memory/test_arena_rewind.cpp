// ArenaRewind: the scoped mark of an Arena (DS-708).
#include <gtest/gtest.h>

#include "drift/core/memory/Arena.hpp"
#include "drift/core/memory/Rewind.hpp"

using drift::core::memory::Arena;
using drift::core::memory::ArenaRewind;

TEST(TestArenaRewind, AnArenaIsBackWhereItWasWhenTheScopeEnds) {
  Arena arena(1024);
  static_cast<void>(arena.allocate(16, 8));  // only the space it takes matters here
  const std::size_t before = arena.inUse();
  {
    ArenaRewind step(arena);
    static_cast<void>(arena.allocate(512, 8));
  }
  EXPECT_EQ(arena.inUse(), before);
}
