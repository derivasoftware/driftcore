// The memory module's failures across its types (CST-00050-1, CST-00051-1; DS-741): a misuse stops a checked build
// with a message naming the type and the operation, a limit throws LimitExceeded naming the type and the limit, a
// failed block leaves the object as it was, and whatever takes no memory is noexcept. Names as design/ds/memory.ds
// gives them (driftcore dev/mem-design 22914cd).
// This file holds Region, Arena, Offset and the scoped rewinds (w2:pS); Column, Strings, Csr and Bitset add their rows
// where each test says so (w2:p24).
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory_resource>
#include <stdexcept>
#include <type_traits>
#include <new>
#include <string>
#include <utility>
#include <vector>

#include "../../../../unit/drift/core/memory/memory_test_build.hpp"
#include "../../../../unit/drift/core/memory/memory_test_seam.hpp"
#include "drift/core/memory/Arena.hpp"
#include "drift/core/memory/LimitExceeded.hpp"
#include "drift/core/memory/Offset.hpp"
#include "drift/core/memory/Region.hpp"
#include "drift/core/memory/Rewind.hpp"

using namespace drift::core::memory;
using drift::core::memory::testing::Seam;

namespace {
// a misuse in a checked build stops with a message that names the type and the operation, in that order
#define DRIFT_EXPECT_MISUSE_SAYS(statement, says)                                                   \
  do {                                                                                              \
    if (DRIFT_TEST_CHECKED_BUILD) {                                                                 \
      EXPECT_DEATH(statement, says);                                                                \
    } else {                                                                                        \
      GTEST_SKIP() << "a misuse is checked only when DRIFT_MEMORY_CHECKS is on";                    \
    }                                                                                               \
  } while (0)

// a Region as bytes and counters, to find it unchanged after a failure
struct RegionSeen {
  explicit RegionSeen(const Region& r)
      : bytes(r.used() ? std::vector<std::byte>(r.data(), r.data() + r.used()) : std::vector<std::byte>{}),
        data(r.data()), capacity(r.capacity()), highWater(r.highWater()), relocations(r.relocations()) {}
  bool operator==(const RegionSeen& o) const {
    return bytes == o.bytes && data == o.data && capacity == o.capacity && highWater == o.highWater &&
           relocations == o.relocations;
  }
  std::vector<std::byte> bytes;
  const std::byte* data;
  std::size_t capacity, highWater, relocations;
};

// every N a run of `operation` takes a block for, failed in turn, each leaving the object as it was; then once unfailed
void failEachBlockOf(const std::function<std::size_t(Seam&, std::size_t)>& operation, const std::string& name) {
  Seam seam;
  const std::size_t takes = operation(seam, 0);  // the dry run: how many blocks it takes
  ASSERT_GE(takes, 1u) << name << " takes no block: a test that fails none proves nothing";
  for (std::size_t n = 1; n <= takes; ++n) operation(seam, n);
}
}  // namespace

// VER-00625-1 (catalogue E1, E5, SE1)
TEST(TestFailuresRuns, EveryAllocatingOperationIsUnchangedWhenItsNthBlockFails) {
  DRIFT_REQUIRE_SEAM();
  // each operation: build the object, take what it holds, run the operation failing its nth block (0: none), and
  // when it fails find the object as it was; answer how many blocks the operation took
  const auto onRegion = [](const std::function<void(Region&)>& prepare, const std::function<void(Region&)>& op) {
    return [prepare, op](Seam& seam, std::size_t nth) -> std::size_t {
      Region region(64);
      prepare(region);
      const RegionSeen seen(region);
      const std::size_t before = seam.taken();
      seam.failAt(nth);
      if (nth == 0) {
        op(region);
        return seam.taken() - before;
      }
      EXPECT_THROW(op(region), std::bad_alloc) << "block " << nth;
      seam.failAt(0);
      EXPECT_TRUE(RegionSeen(region) == seen) << "block " << nth;
      return 0;
    };
  };
  const auto filled = [](Region& r) { r.allocate<std::uint32_t>(16); };
  failEachBlockOf(onRegion(filled, [](Region& r) { r.allocate<std::uint64_t>(100); }), "Region::allocate");
  failEachBlockOf(onRegion(filled, [](Region& r) { const Region copy(r); }), "Region(const Region&)");
  failEachBlockOf(onRegion(filled,
                           [](Region& r) {
                             Region source(64);
                             source.allocate<char>(200);
                             r = source;
                           }),
                  "Region::operator=");
  failEachBlockOf(onRegion(filled,
                           [](Region& r) {
                             Region part(64);
                             part.allocate<char>(10);
                             r.append(part);
                           }),
                  "Region::append");
  failEachBlockOf(onRegion(filled, [](Region& r) { r.append(r); }), "Region::append(itself)");
  failEachBlockOf(onRegion(
                      [](Region& r) {
                        r.allocate<std::uint64_t>(200);
                        r.rewind(8);
                      },
                      [](Region& r) { r.trim(); }),
                  "Region::trim");
  // the copy-assign's target: as it was when the copy fails (the strong guarantee)
  {
    Seam seam;
    Region target(256);
    target.allocate<std::uint64_t>(5);
    Region source(64);
    source.allocate<char>(100);
    const RegionSeen seen(target);
    seam.failAt(1);
    EXPECT_THROW(target = source, std::bad_alloc);
    EXPECT_TRUE(RegionSeen(target) == seen);
  }
  // an arena's request that opens a chunk, regular and large
  for (const std::size_t request : {std::size_t{400}, std::size_t{1} << 20}) {
    Seam seam;
    Arena arena(256);
    auto* live = static_cast<std::uint32_t*>(arena.allocate(200, 4));
    live[49] = 49;
    const std::size_t chunks = arena.chunks(), inUse = arena.inUse(), allocations = arena.allocations();
    const std::size_t highWater = arena.highWater();
    seam.failAt(1);
    EXPECT_THROW(static_cast<void>(arena.allocate(request, 8)), std::bad_alloc) << request;
    EXPECT_EQ(arena.chunks(), chunks);
    EXPECT_EQ(arena.inUse(), inUse);
    EXPECT_EQ(arena.allocations(), allocations);
    EXPECT_EQ(arena.highWater(), highWater);
    EXPECT_EQ(live[49], 49u);
  }
  // w2:p24: Column (push, append, reserve, copy), Strings (intern, absorb), Csr (build), Bitset (resize) here
}

// VER-00625-1 (catalogue M2, M5, M6, L8, L10, L13, L21, AN4)
TEST(TestFailuresRuns, EveryMisuseStopsWithItsMessageInACheckedBuild) {
  Region region(64);
  region.allocate<std::uint32_t>(4);
  DRIFT_EXPECT_MISUSE_SAYS(region.rewind(region.mark() + 4), "Region.*rewind");
  DRIFT_EXPECT_MISUSE_SAYS(region.at(Offset<std::uint32_t>{16}), "Region.*at");
  DRIFT_EXPECT_MISUSE_SAYS(region.at(Offset<std::uint32_t>{}), "Region.*at");
  DRIFT_EXPECT_MISUSE_SAYS(
      [&region] {
        RegionRewind guard(region);
        region.reset();
        region.allocate<char>();
      }(),
      "Region.*rewind");

  Arena arena(256);
  static_cast<void>(arena.allocate(100, 8));
  DRIFT_EXPECT_MISUSE_SAYS(static_cast<void>(arena.allocate(8, 3)), "Arena.*allocate");
  DRIFT_EXPECT_MISUSE_SAYS(static_cast<void>(arena.allocate(8, 8192)), "Arena.*allocate");
  DRIFT_EXPECT_MISUSE_SAYS(arena.trim(), "Arena.*trim");
  const ArenaMark ahead = arena.mark();
  arena.reset();
  DRIFT_EXPECT_MISUSE_SAYS(arena.rewind(ahead), "Arena.*rewind");
  DRIFT_EXPECT_MISUSE_SAYS(
      [&arena] {
        void* p = arena.allocate(64, 8);
        arena.reset();
        arena.deallocate(p, 64, 8);
      }(),
      "Arena.*deallocate");
  DRIFT_EXPECT_MISUSE_SAYS(
      [] {
        Arena later(256);
        static_cast<void>(later.allocate(200, 8));
        const ArenaMark inChunk0 = later.mark();
        void* inChunk1 = later.allocate(400, 8);
        later.rewind(inChunk0);
        later.deallocate(inChunk1, 400, 8);  // in a chunk past the one the arena stands in
      }(),
      "Arena.*deallocate");
  if (DRIFT_TEST_SEAM) {  // the seam's own misuse: a name no LimitExceeded carries
    DRIFT_EXPECT_MISUSE_SAYS(BlockSource::lowerReach("Regions", 10), "BlockSource.*lowerReach");
  }
  // w2:p24: Column, Strings, Csr and Bitset's misuses here, each with its type and operation
}

// VER-00625-1 (catalogue LM1, LM2, LM11)
TEST(TestFailuresRuns, EveryLimitThrowsLimitExceededNamingTypeLimitAndRequest) {
  const auto expectLimit = [](const std::function<void()>& op, std::size_t limit, const char* what) {
    try {
      op();
      ADD_FAILURE() << what << ": no LimitExceeded";
    } catch (const LimitExceeded& exceeded) {
      EXPECT_EQ(exceeded.type(), "Region") << what;
      EXPECT_EQ(exceeded.limit(), limit) << what;
      EXPECT_NE(exceeded.requested(), 0u) << what;
      EXPECT_NE(std::string(exceeded.what()).find("Region"), std::string::npos) << what;
      const std::length_error& asLengthError = exceeded;  // a std::length_error, for callers that catch the standard
      static_cast<void>(asLengthError);
    }
  };
  Region region(64);
  region.allocate<char>(10);
  const std::size_t reach = 0xFFFFFFFFu;  // a 32-bit offset's
  expectLimit([&region] { region.allocate<std::uint64_t>(SIZE_MAX / 8 + 1); }, reach, "a count whose bytes wrap");
  expectLimit([&region] { region.allocate<char>((std::size_t{1} << 32) - 10); }, reach, "an end past the reach");
  if (DRIFT_TEST_SEAM) {
    Seam seam;
    seam.lowerReach("Region", 100);
    Region near(64);
    near.allocate<char>(90);
    Region part(64);
    part.allocate<char>(1);
    expectLimit([&near, &part] { near.append(part); }, 100, "an append past the reach");
    expectLimit([&near] { near.allocate<char>(11); }, 100, "an allocation past a lowered reach");
    seam.lowerReach("Region", 200);
    Region low(64);
    low.allocate<char>(10);  // its base, 64, inside the reach: the other's 150 bytes carry it past
    Region large(64);
    large.allocate<char>(150);
    expectLimit([&low, &large] { low.append(large); }, 200, "an append whose bytes pass the reach");
  }
  if (DRIFT_TEST_SEAM) {  // the seam lowers each kind by the name its LimitExceeded carries, and no other kind
    const std::pair<const char*, Reach> kinds[] = {{"Region", Reach::RegionBytes},          {"Column", Reach::ColumnRows},
                                                   {"Strings names", Reach::StringsNames}, {"Strings bytes", Reach::StringsBytes},
                                                   {"Csr", Reach::CsrNodes},               {"Bitset", Reach::BitsetIds}};
    for (std::size_t k = 0; k < 6; ++k) {
      Seam seam;
      const std::size_t others = BlockSource::reach(kinds[(k + 1) % 6].second);
      seam.lowerReach(kinds[k].first, 77);
      EXPECT_EQ(BlockSource::reach(kinds[k].second), 77u) << kinds[k].first;
      EXPECT_EQ(BlockSource::reach(kinds[(k + 1) % 6].second), others) << kinds[k].first;
    }
  }
  // w2:p24: Column, Strings, Csr and Bitset's limits here, each naming its own type
}

// VER-00626-1 (CST-00051-1)
TEST(TestFailuresRuns, EveryOperationThatTakesNoMemoryIsNoexcept) {
  Region region(64);
  const Region& constRegion = region;
  Offset<std::uint32_t> offset{};
  static_assert(noexcept(region.at(offset)) && noexcept(constRegion.at(offset)), "Region::at");
  static_assert(noexcept(region.mark()) && noexcept(region.rewind(0u)) && noexcept(region.reset()), "marks");
  static_assert(noexcept(region.data()) && noexcept(region.used()) && noexcept(region.capacity()), "readers");
  static_assert(noexcept(region.highWater()) && noexcept(region.relocations()), "counters");
  static_assert(noexcept(region == constRegion) && noexcept(region != constRegion), "equality");
  static_assert(std::is_nothrow_move_constructible<Region>::value && std::is_nothrow_move_assignable<Region>::value,
                "moves");
  static_assert(std::is_nothrow_destructible<Region>::value, "Region's destructor");
  static_assert(noexcept(offset.valid()) && noexcept(offset == offset) && noexcept(offset != offset), "Offset");

  Arena arena(64);
  const ArenaMark mark{};
  static_assert(noexcept(arena.mark()) && noexcept(arena.rewind(mark)) && noexcept(arena.reset()), "Arena marks");
  static_assert(noexcept(arena.trim()), "Arena::trim gives back, takes nothing");
  static_assert(noexcept(arena.chunks()) && noexcept(arena.inUse()) && noexcept(arena.highWater()) &&
                    noexcept(arena.allocations()),
                "Arena counters");
  static_assert(std::is_nothrow_destructible<Arena>::value, "Arena's destructor");
  static_assert(std::is_nothrow_destructible<RegionRewind>::value && std::is_nothrow_destructible<ArenaRewind>::value,
                "the scoped rewinds' destructors");
  static_assert(std::is_nothrow_constructible<RegionRewind, Region&>::value &&
                    std::is_nothrow_constructible<ArenaRewind, Arena&>::value,
                "taking a mark");
  // w2:p24: Column, Strings, Csr and Bitset's reads, views, truncates and counters here
  SUCCEED();
}
