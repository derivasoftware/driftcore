// The invalidation table of design/ds/memory.ds, row by row (CST: every handle is valid exactly as the table says;
// w2:pC's review #1): each test holds every kind of handle across one operation and uses it as its cell says.
// V: the value reads the same. R: valid but given back, poisoned under ASan, so a read is reported. X: invalid, a
// heap-use-after-free under ASan, or a misuse a checked build stops. Cells that need ASan or a checked build are
// checked where the build can see them and pass silently elsewhere, so every V cell is checked in every build.
#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <memory_resource>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "drift/core/memory/Arena.hpp"
#include "drift/core/memory/Bitset.hpp"
#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Csr.hpp"
#include "drift/core/memory/Region.hpp"
#include "drift/core/memory/Strings.hpp"
#include "../../../../unit/drift/core/memory/memory_test_build.hpp"

using namespace drift::core::memory;

namespace {

// a read the compiler cannot drop
template <class T>
T read(const T* p) {
  return *static_cast<const volatile T*>(p);
}

// an X cell: a read through a freed block, reported by ASan
#define EXPECT_FREED(statement)                              \
  do {                                                       \
    if (DRIFT_TEST_ASAN) EXPECT_DEATH(statement, "heap-use-after-free"); \
  } while (0)
// an R cell: a read of bytes given back to the block, reported by ASan as poisoned
#define EXPECT_POISONED(statement)                         \
  do {                                                     \
    if (DRIFT_TEST_ASAN) EXPECT_DEATH(statement, "use-after-poison"); \
  } while (0)
// an X cell a checked build stops
#define EXPECT_MISUSE(statement)                                     \
  do {                                                               \
    if (DRIFT_TEST_CHECKED_BUILD) EXPECT_DEATH(statement, "misuse"); \
  } while (0)

Column<std::uint32_t> column(std::initializer_list<std::uint32_t> values) {
  Column<std::uint32_t> c;
  for (std::uint32_t v : values) c.push(v);
  return c;
}

}  // namespace

TEST(TestLifetimesRuns, AllocateThatRelocates) {
  Region region(64);
  const Offset<std::uint32_t> o = region.allocate<std::uint32_t>(16);  // the block is full
  region.at(o)[3] = 33;
  const std::uint32_t* p = region.at(o);
  const std::uint32_t m = region.mark();
  region.allocate<std::uint32_t>(64);  // relocates
  EXPECT_EQ(region.at(o)[3], 33u);     // O: V
  EXPECT_EQ(m, 64u);                   // M: V
  EXPECT_FREED(read(p + 3));           // P: X

  Column<std::uint32_t> rows;
  for (std::uint32_t i = 0; rows.size() < rows.capacityRows(); ++i) rows.push(i);
  const std::uint32_t* data = rows.data();
  rows.push(7);                 // relocates
  EXPECT_EQ(rows[5], 5u);       // a row: V
  EXPECT_FREED(read(data + 5));  // P: X

  Strings names(1, 1);
  const Strings::NameId id = names.intern("shop@store::Cart");
  const std::string_view view = names.view(id);
  for (int i = 0; i < 200; ++i) names.intern("name-" + std::to_string(i));  // the blob moves
  EXPECT_EQ(names.view(id), "shop@store::Cart");  // an id: V
  EXPECT_FREED(read(view.data()));                 // W: X

  Csr csr;
  csr.build(2, column({0, 1}), column({1, 0}));
  const CsrRange range = csr.targets(0);
  Column<std::uint32_t> from, to;
  for (std::uint32_t i = 0; i < 500; ++i) {
    from.push(i % 2);
    to.push(i % 2);
  }
  csr.build(2, from, to);       // a larger build moves the targets
  EXPECT_FREED(read(range.first));  // W: X
}

TEST(TestLifetimesRuns, AllocateThatFits) {
  Region region(4096);
  const Offset<std::uint64_t> o = region.allocate<std::uint64_t>(4);
  region.at(o)[1] = 11;
  const std::uint64_t* p = region.at(o);
  region.allocate<std::uint64_t>(100);  // fits: no relocation
  EXPECT_EQ(region.relocations(), 0u);
  EXPECT_EQ(read(p + 1), 11u);  // P: V
  EXPECT_EQ(region.at(o)[1], 11u);

  Strings names(64, 4096);
  const Strings::NameId id = names.intern("kept");
  const std::string_view view = names.view(id);
  names.intern("another");                    // fits in the blob
  EXPECT_EQ(names.find("kept"), id);          // a find never invalidates
  EXPECT_EQ(std::string(view), "kept");       // W: V

  Arena arena(4096);
  std::pmr::vector<int> v({1, 2, 3}, &arena);
  const int* element = v.data();
  void* more = arena.allocate(64, 8);  // fits
  static_cast<void>(more);
  EXPECT_EQ(read(element + 2), 3);  // C: V
}

TEST(TestLifetimesRuns, ArenaNewChunk) {
  Arena arena(256);
  std::pmr::vector<int> v({4, 5, 6}, &arena);
  const int* element = v.data();
  const ArenaMark m = arena.mark();
  for (int i = 0; i < 3; ++i) static_cast<void>(arena.allocate(4096, 8));  // second, third, fourth chunks
  EXPECT_GE(arena.chunks(), 2u);
  EXPECT_EQ(read(element + 1), 5);  // C: V, Arena memory never moves
  EXPECT_EQ(arena.mark().chunk, arena.chunks() - 1);
  arena.rewind(m);  // M: V
  EXPECT_EQ(v[2], 6);
}

TEST(TestLifetimesRuns, RewindAtOrBelow) {
  Region region(256);
  region.allocate<std::uint32_t>(2);
  const std::uint32_t m = region.mark();
  const Offset<std::uint32_t> after = region.allocate<std::uint32_t>(4);
  const std::uint32_t* p = region.at(after);
  const std::uint32_t later = region.mark();
  region.rewind(m);
  EXPECT_POISONED(read(p));                         // P: R
  EXPECT_MISUSE(static_cast<void>(region.at(after)));  // O: X in a checked build
  EXPECT_MISUSE(region.rewind(later));              // M after the mark: X

  Column<std::uint32_t> rows = column({1, 2, 3, 4});
  const std::uint32_t* row = rows.data();
  rows.truncate(1);
  EXPECT_POISONED(read(row + 2));        // P: R
  EXPECT_MISUSE(static_cast<void>(rows[2]));  // a row past the size: X

  Arena arena(4096);
  const ArenaMark am = arena.mark();
  auto* q = static_cast<int*>(arena.allocate(sizeof(int) * 4, alignof(int)));
  q[1] = 9;
  arena.rewind(am);
  EXPECT_POISONED(read(q + 1));  // P into the arena: R
  {
    Arena inner(4096);
    const ArenaMark im = inner.mark();
    EXPECT_MISUSE({
      std::pmr::vector<int> stale({1, 2, 3}, &inner);
      inner.rewind(im);
    });  // C: X, the container outlives its rewind
  }
}

TEST(TestLifetimesRuns, RewindAbove) {
  Region region(256);
  const Offset<std::uint32_t> before = region.allocate<std::uint32_t>(4);
  region.at(before)[2] = 22;
  const std::uint32_t* p = region.at(before);
  const std::uint32_t early = region.mark();
  const std::uint32_t m = region.mark();
  region.allocate<std::uint32_t>(10);
  region.rewind(m);
  EXPECT_EQ(read(p + 2), 22u);           // P: V
  EXPECT_EQ(region.at(before)[2], 22u);  // O: V
  region.rewind(early);                  // M: V

  Arena arena(4096);
  std::pmr::vector<int> kept({7, 8}, &arena);
  const ArenaMark am = arena.mark();
  static_cast<void>(arena.allocate(100, 8));
  arena.rewind(am);
  EXPECT_EQ(kept[1], 8);  // C: V
}

TEST(TestLifetimesRuns, Reset) {
  Region region(256);
  const Offset<std::uint32_t> o = region.allocate<std::uint32_t>(4);
  const std::uint32_t* p = region.at(o);
  region.reset();
  EXPECT_POISONED(read(p));                       // P: R
  EXPECT_MISUSE(static_cast<void>(region.at(o)));  // O: X
  region.rewind(0);                               // the mark of zero: V

  Strings names;
  const Strings::NameId id = names.intern("gone");
  const std::string_view view = names.view(id);
  names.reset();
  EXPECT_POISONED(read(view.data()));            // W: R
  EXPECT_MISUSE(static_cast<void>(names.view(id)));  // an id: X

  Arena arena(4096);
  auto* q = static_cast<int*>(arena.allocate(sizeof(int), alignof(int)));
  arena.reset();
  EXPECT_POISONED(read(q));  // R
}

TEST(TestLifetimesRuns, RegionTrim) {
  Region region(64);
  const Offset<std::uint32_t> o = region.allocate<std::uint32_t>(8);
  region.at(o)[7] = 77;
  region.allocate<std::uint32_t>(1000);
  const std::uint32_t m = 32;  // the use before the large allocation
  region.rewind(m);
  const std::uint32_t* p = region.at(o);
  region.trim();
  EXPECT_LT(region.capacity(), 4000u);
  EXPECT_EQ(region.at(o)[7], 77u);  // O below the use: V
  region.rewind(m);                 // M: V
  EXPECT_FREED(read(p));            // P: X
}

TEST(TestLifetimesRuns, ArenaTrim) {
  Arena arena(256);
  auto* far = static_cast<int*>(arena.allocate(4096, alignof(int)));  // in a second chunk
  const ArenaMark m = arena.mark();
  arena.reset();
  arena.trim();
  EXPECT_EQ(arena.chunks(), 1u);
  EXPECT_FREED(read(far));             // C and P into a chunk given back: X
  EXPECT_MISUSE(arena.rewind(m));      // M into a chunk gone: X
}

TEST(TestLifetimesRuns, Copy) {
  Region region(64);
  const Offset<std::uint32_t> o = region.allocate<std::uint32_t>(4);
  region.at(o)[0] = 5;
  const std::uint32_t* p = region.at(o);
  const std::uint32_t m = region.mark();
  Region copy(region);
  EXPECT_EQ(read(p), 5u);          // P in the source: V
  EXPECT_EQ(copy.at(o)[0], 5u);    // O names the same in the copy
  EXPECT_NE(copy.at(o), p);        // the copy's own block
  copy.rewind(m);                  // M names the same in the copy

  Strings names;
  const Strings::NameId id = names.intern("both");
  const std::string_view view = names.view(id);
  const Strings other = names;
  EXPECT_EQ(std::string(view), "both");  // W in the source: V
  EXPECT_EQ(other.view(id), "both");
}

TEST(TestLifetimesRuns, Move) {
  Region region(64);
  const Offset<std::uint32_t> o = region.allocate<std::uint32_t>(4);
  region.at(o)[2] = 42;
  const std::uint32_t* p = region.at(o);
  const std::uint32_t m = region.mark();
  Region target(std::move(region));
  EXPECT_EQ(read(p + 2), 42u);         // P stays V in the target: the block moved with it
  EXPECT_EQ(target.at(o)[2], 42u);     // O in the target: V
  target.rewind(m);                    // M in the target: V
  EXPECT_MISUSE(static_cast<void>(region.at(o)));  // in the source: X
  EXPECT_MISUSE(region.rewind(m));

  Strings names;
  const Strings::NameId id = names.intern("moved");
  const std::string_view view = names.view(id);
  Strings moved(std::move(names));
  EXPECT_EQ(std::string(view), "moved");  // W in the target: V
  EXPECT_EQ(moved.view(id), "moved");
  EXPECT_MISUSE(static_cast<void>(names.view(id)));  // the source holds no name
}

TEST(TestLifetimesRuns, Destroy) {
  const std::uint32_t* p = nullptr;
  {
    Region region(64);
    const Offset<std::uint32_t> o = region.allocate<std::uint32_t>(4);
    p = region.at(o);
  }
  EXPECT_FREED(read(p));  // every handle: X
  const int* element = nullptr;
  {
    Arena arena(256);
    std::pmr::vector<int> v({1, 2}, &arena);
    element = v.data();
  }
  EXPECT_FREED(read(element));
}

TEST(TestLifetimesRuns, AnArenaIsNeitherCopiedNorMoved) {
  static_assert(!std::is_copy_constructible<Arena>::value, "containers hold its address");
  static_assert(!std::is_move_constructible<Arena>::value, "containers hold its address");
  static_assert(!std::is_copy_assignable<Arena>::value, "containers hold its address");
  static_assert(!std::is_move_assignable<Arena>::value, "containers hold its address");
  SUCCEED();
}

TEST(TestLifetimesRuns, EveryOperationOnAMovedFromObjectBehavesAsOnANewOne) {
  Region region(64);
  region.allocate<std::uint64_t>(4);
  Region r2(std::move(region));
  EXPECT_EQ(region.used(), 0u);
  EXPECT_EQ(region.allocate<std::uint32_t>().bytes, 0u);
  region.trim();
  region.reset();
  Region copy(region);
  EXPECT_EQ(copy, region);

  Column<std::uint32_t> rows = column({1, 2});
  Column<std::uint32_t> c2(std::move(rows));
  EXPECT_TRUE(rows.empty());
  const std::uint32_t outside[] = {9, 8};
  rows.append(outside, 2);  // a range outside a column that has no block yet
  rows.push(rows[0]);
  EXPECT_EQ(rows[2], 9u);

  Strings names;
  names.intern("a");
  Strings n2(std::move(names));
  EXPECT_EQ(names.find("a"), Strings::none());
  EXPECT_EQ(names.intern("b"), 0u);

  Csr csr;
  csr.build(2, column({0}), column({1}));
  Csr k2(std::move(csr));
  EXPECT_EQ(csr.nodes(), 0u);
  csr.build(1, column({0}), column({0}));
  EXPECT_EQ(csr.edges(), 1u);

  Bitset set(70);
  set.set(3);
  Bitset s2(std::move(set));
  EXPECT_EQ(set.size(), 0u);
  set.resize(10);
  set.set(9);
  EXPECT_EQ(set.count(), 1u);
}

TEST(TestLifetimesRuns, EveryTypeFreesOnlyWhatItTookAndLeaksNothing) {
  // every type through its growth, copies, moves and resets; ASan's leak check and valgrind's memcheck at exit say
  // whether anything was freed twice, freed that it did not take, or kept
  for (int round = 0; round < 3; ++round) {
    Region region(16);
    for (int i = 0; i < 100; ++i) region.allocate<std::uint64_t>(3);
    Region copy(region);
    Region moved(std::move(copy));
    region.trim();
    Arena arena(256);
    std::pmr::vector<std::string> strings(&arena);
    for (int i = 0; i < 50; ++i) strings.push_back(std::string(40, 'x'));
    Column<std::uint32_t> rows;
    for (std::uint32_t i = 0; i < 1000; ++i) rows.push(i);
    Strings names;
    for (int i = 0; i < 300; ++i) names.intern("n" + std::to_string(i));
    Strings absorbed;
    absorbed.absorb(names);
    Csr csr;
    csr.build(1000, rows, rows);
    Bitset set(5000);
    set.set(4999);
    Bitset other = set;
    other.unite(set);
  }
  SUCCEED();
}
