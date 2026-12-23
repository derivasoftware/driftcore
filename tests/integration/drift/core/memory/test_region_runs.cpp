// The Region in the uses it is for (DS-708, DS-709, DS-741): one test per verification of design/ds/memory.ds,
// with the names it gives them; the titles cite MEMORY-TEST-CATALOGUE.md's ids.
// A misuse is a death test in a checked build (DRIFT_MEMORY_CHECKS), unchecked in Release (v2.2); a
// limit throws LimitExceeded and a failed block std::bad_alloc, each leaving the region as it was (CST-00050-1).
// @verifies VER-00566-1
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <string>
#include <utility>
#include <vector>

#include "../../../../unit/drift/core/memory/memory_test_build.hpp"
#include "../../../../unit/drift/core/memory/memory_test_seam.hpp"
#include "drift/core/memory/LimitExceeded.hpp"
#include "drift/core/memory/Region.hpp"
#include "drift/core/memory/Rewind.hpp"

using namespace drift::core::memory;
using drift::core::memory::testing::Seam;

namespace {
struct Row {  // plain data: ids and offsets, no pointer, no string
  std::uint32_t id;
  std::uint32_t kind;
  Offset<std::uint32_t> targets;
  std::uint32_t count;
};

template <std::size_t A>
struct alignas(A) Aligned {
  unsigned char value;
};

// the bytes a region holds, to compare a region with itself before and after
std::vector<std::byte> bytesOf(const Region& region) {
  return region.used() == 0 ? std::vector<std::byte>{}
                            : std::vector<std::byte>(region.data(), region.data() + region.used());
}

// a unit of a parallel phase: a region of its own, written by the same steps whatever runs it
Region unit(std::uint32_t seed) {
  Region region(64);
  const Offset<std::uint32_t> head = region.allocate<std::uint32_t>(3);
  for (std::uint32_t i = 0; i < 3; ++i) region.at(head)[i] = seed * 10 + i;
  region.allocate<char>(seed % 5 + 1);  // an odd tail, so the next unit's base must be aligned
  return region;
}

// everything a failed operation must leave as it was
struct Seen {
  explicit Seen(const Region& r)
      : bytes(bytesOf(r)), data(r.data()), capacity(r.capacity()), highWater(r.highWater()),
        relocations(r.relocations()) {}
  std::vector<std::byte> bytes;
  const std::byte* data;
  std::size_t capacity, highWater, relocations;
};
void expectAsSeen(const Region& r, const Seen& seen) {
  EXPECT_EQ(bytesOf(r), seen.bytes);
  EXPECT_EQ(r.data(), seen.data);
  EXPECT_EQ(r.capacity(), seen.capacity);
  EXPECT_EQ(r.highWater(), seen.highWater);
  EXPECT_EQ(r.relocations(), seen.relocations);
}

}  // namespace

// ---- offsets, growth and alignment

// VER-00408-2
// @verifies VER-00408-2
TEST(TestRegionRuns, OffsetsNameTheSameValuesAfterTheRegionGrowsAndMoves) {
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
  const Region moved = [&] { return std::move(region); }();  // one block: moved as is
  EXPECT_EQ(moved.at(rows[499])->id, 499u);
  EXPECT_EQ(moved.at(moved.at(rows[250])->targets)[0], 250u);
}

// REQ-00349-1
// @verifies VER-00410-1
TEST(TestRegionRuns, ARegionTakesItsEstimateFirstAndGrowsOnlyWhenAnAllocationDoesNotFit) {
  Region region(4096);
  EXPECT_EQ(region.capacity(), 4096u);
  region.allocate<std::uint64_t>(512);  // exactly the estimate
  EXPECT_EQ(region.relocations(), 0u);
  EXPECT_EQ(region.capacity(), 4096u);
  region.allocate<std::uint8_t>();  // one byte more does not fit
  EXPECT_EQ(region.relocations(), 1u);
  EXPECT_GT(region.capacity(), 4096u);
}

// REQ-00500-1 (catalogue R2, R5)
// @verifies VER-00560-1
TEST(TestRegionRuns, AZeroEstimateTakesSixtyFourBytesAndGrows) {
  for (const std::size_t estimate : {std::size_t{0}, std::size_t{1}, std::size_t{63}}) {
    Region region(estimate);
    EXPECT_EQ(region.capacity(), 64u) << estimate;
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(region.data()) % 64, 0u);
    region.allocate<char>(64);
    EXPECT_EQ(region.relocations(), 0u) << estimate;
    region.allocate<char>();  // doubled from the 64 it has, never from zero
    EXPECT_EQ(region.relocations(), 1u) << estimate;
    EXPECT_EQ(region.capacity(), 128u) << estimate;
  }
}

// REQ-00350-2 (catalogue AN1)
// @verifies VER-00411-2
TEST(TestRegionRuns, EachPlaceIsAlignedForItsType) {
  Region region(4096);
  const auto onePlace = [&region](std::size_t alignment, std::uint32_t bytes) {
    region.allocate<char>();  // an odd position before each
    EXPECT_EQ(bytes % alignment, 0u) << alignment;
  };
  onePlace(2, region.allocate<std::uint16_t>().bytes);
  onePlace(4, region.allocate<std::uint32_t>().bytes);
  onePlace(8, region.allocate<std::uint64_t>().bytes);
  onePlace(8, region.allocate<double>(4).bytes);
  onePlace(16, region.allocate<Aligned<16>>().bytes);
  onePlace(32, region.allocate<Aligned<32>>().bytes);
  onePlace(64, region.allocate<Aligned<64>>().bytes);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(region.data()) % kBlockAlignment, 0u);  // the block itself (D3)
}

// REQ-00350-2 (catalogue AN5)
// @verifies VER-00411-2
TEST(TestRegionRuns, EachPlaceIsAlignedUpTo64BytesAfterARelocation) {
  Region region(64);
  std::vector<Offset<Aligned<64>>> wide;
  std::vector<Offset<Aligned<32>>> mid;
  for (int i = 0; i < 40; ++i) {
    region.allocate<char>(3);
    wide.push_back(region.allocate<Aligned<64>>());
    region.allocate<char>();
    mid.push_back(region.allocate<Aligned<32>>());
  }
  ASSERT_GE(region.relocations(), 3u);  // the block moved several times
  for (const Offset<Aligned<64>> o : wide) {
    EXPECT_EQ(o.bytes % 64, 0u);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(region.at(o)) % 64, 0u);
  }
  for (const Offset<Aligned<32>> o : mid) EXPECT_EQ(reinterpret_cast<std::uintptr_t>(region.at(o)) % 32, 0u);
}

// CST-00015-2 (catalogue AN2)
// @verifies VER-00422-2
TEST(TestRegionRuns, ARegionHoldsOnlyPlainDataAlignedAtMostTo64Bytes) {
  static_assert(Region::holds<Row>(), "ids and offsets are plain data");
  static_assert(Region::holds<std::uint64_t>(), "integers are plain data");
  static_assert(Region::holds<Aligned<64>>(), "a row aligned to a cache line is held (D3)");
  static_assert(!Region::holds<Aligned<128>>(), "past the block's 64 bytes it is not");
  static_assert(!Region::holds<std::string>(), "a string owns memory elsewhere");
  static_assert(!Region::holds<std::vector<int>>(), "a vector owns memory elsewhere");
  static_assert(!Region::holds<int*>(), "a pointer names memory outside the block");
  // and asked at run time, as a caller choosing where to put a type does
  const std::vector<bool> asked = {Region::holds<Row>(), Region::holds<Aligned<64>>(), Region::holds<int*>(),
                                   Region::holds<std::string>(), Region::holds<Aligned<128>>()};
  EXPECT_EQ(asked, (std::vector<bool>{true, true, false, false, false}));
  Region region(64);
  region.allocate<char>();
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(region.at(region.allocate<Aligned<64>>())) % 64, 0u);
}

// ---- limits

// REQ-00502-1 (catalogue LM1)
// @verifies VER-00562-1
TEST(TestRegionRuns, ACountWhoseByteSizeWrapsThrowsLimitExceeded) {
  Region region(64);
  region.allocate<std::uint32_t>(3);
  const Seen seen(region);
  const std::size_t wraps = SIZE_MAX / sizeof(std::uint64_t) + 1;  // times eight wraps size_t
  try {
    region.allocate<std::uint64_t>(wraps);
    ADD_FAILURE() << "no LimitExceeded";
  } catch (const LimitExceeded& limit) {
    EXPECT_EQ(limit.type(), "Region");
  }
  expectAsSeen(region, seen);
  EXPECT_THROW(region.allocate<std::uint64_t>(SIZE_MAX), LimitExceeded);
  expectAsSeen(region, seen);
}

// REQ-00502-1 (catalogue LM2)
// @verifies VER-00562-1
TEST(TestRegionRuns, AnEndPastTheReachThrowsLimitExceeded) {
  Region region(64);
  region.allocate<char>(10);
  const Seen seen(region);
  const std::size_t past = (std::size_t{1} << 32) - 10;  // an end of 2^32: one byte past a 32-bit offset's reach
  EXPECT_THROW(region.allocate<char>(past), LimitExceeded);
  expectAsSeen(region, seen);
  EXPECT_THROW(region.allocate<std::uint32_t>(past / 4 + 1), LimitExceeded);
  expectAsSeen(region, seen);
}

// CST-00016-2 (catalogue LM2, LM11)
// @verifies VER-00423-2
TEST(TestRegionRuns, ARegionHoldsUpToTheReachAndThrowsLimitExceededPastIt) {
  DRIFT_REQUIRE_SEAM();
  Seam seam;
  seam.lowerReach("Region", 1000);
  Region region(64);
  region.allocate<char>(3);
  const Offset<std::uint32_t> rest = region.allocate<std::uint32_t>(249);  // from 4 to exactly 1000
  EXPECT_EQ(rest.bytes, 4u);
  EXPECT_EQ(region.used(), 1000u);
  const Seen seen(region);
  try {
    region.allocate<char>();
    ADD_FAILURE() << "no LimitExceeded";
  } catch (const LimitExceeded& limit) {
    EXPECT_EQ(limit.type(), "Region");
    EXPECT_EQ(limit.limit(), 1000u);
  }
  expectAsSeen(region, seen);
  Region part(64);
  part.allocate<char>();
  EXPECT_THROW(region.append(part), LimitExceeded);  // an append is held to the reach too
  expectAsSeen(region, seen);
  seam.lowerReach("Region", 500);  // a reach below what it already holds: nothing more, of any size
  EXPECT_THROW(region.allocate<char>(), LimitExceeded);
  EXPECT_THROW(region.allocate<std::uint64_t>(0x10000000), LimitExceeded);
  EXPECT_THROW(region.append(part), LimitExceeded);
  expectAsSeen(region, seen);
}

// CST-00016-2 (catalogue R5)
// @verifies VER-00423-2
TEST(TestRegionRuns, AnEstimatePastTheReachIsClamped) {
  DRIFT_REQUIRE_SEAM();
  Seam seam;
  seam.lowerReach("Region", 4096);
  Region region(std::size_t{1} << 20);
  EXPECT_EQ(region.capacity(), 4096u);
  region.allocate<char>(4096);
  EXPECT_EQ(region.relocations(), 0u);
  EXPECT_THROW(region.allocate<char>(), LimitExceeded);
}

// REQ-00503-1 (catalogue LM3)
// @verifies VER-00563-1
TEST(TestRegionRuns, ARequestForZeroValuesNamesNoPlace) {
  Region region(64);
  const Offset<std::uint32_t> atStart = region.allocate<std::uint32_t>(0);
  EXPECT_FALSE(atStart.valid());
  EXPECT_EQ(region.used(), 0u);
  const Offset<char> some = region.allocate<char>(5);
  const Offset<std::uint64_t> inTheMiddle = region.allocate<std::uint64_t>(0);
  EXPECT_FALSE(inTheMiddle.valid());
  EXPECT_EQ(region.used(), 5u);  // not even the padding
  EXPECT_NE(some.bytes, inTheMiddle.bytes);
  if (DRIFT_TEST_SEAM) {
    Seam seam;
    seam.lowerReach("Region", 64);
    Region full(64);
    full.allocate<char>(63);
    EXPECT_FALSE(full.allocate<std::uint64_t>(0).valid());  // at the reach: no place, no limit
    EXPECT_EQ(full.used(), 63u);
  }
}

// ---- failures of the block source

// REQ-00504-1 (catalogue E1, SE1)
// @verifies VER-00564-1
TEST(TestRegionRuns, AFailedGrowthLeavesTheRegionAsItWas) {
  DRIFT_REQUIRE_SEAM();
  Seam seam;
  Region region(64);
  const Offset<std::uint32_t> kept = region.allocate<std::uint32_t>(16);  // the block is full
  region.at(kept)[15] = 15;
  const Seen seen(region);
  seam.failAt(1);
  EXPECT_THROW(region.allocate<std::uint32_t>(), std::bad_alloc);  // allocate
  expectAsSeen(region, seen);
  EXPECT_EQ(region.at(kept)[15], 15u);

  seam.failAt(1);
  EXPECT_THROW(Region copy(region), std::bad_alloc);  // copy
  expectAsSeen(region, seen);
  Region target(4096);
  target.allocate<std::uint64_t>(3);
  const Seen targetSeen(target);
  seam.failAt(1);
  EXPECT_THROW(target = region, std::bad_alloc);  // copy-assign: the target as it was
  expectAsSeen(target, targetSeen);

  Region part(64);
  part.allocate<char>(10);
  seam.failAt(1);
  EXPECT_THROW(region.append(part), std::bad_alloc);  // append
  expectAsSeen(region, seen);

  region.allocate<std::uint32_t>();  // and it still serves once the source does
  EXPECT_EQ(region.relocations(), 1u);
  EXPECT_EQ(region.at(kept)[15], 15u);
}

// ---- marks, rewinds and resets

// REQ-00510-1 (catalogue M1, M3)
// @verifies VER-00570-1
TEST(TestRegionRuns, AMarkNamesTheUseAndMarksNest) {
  Region region(64);
  const std::uint32_t a = region.mark();
  EXPECT_EQ(a, 0u);
  region.allocate<std::uint32_t>(3);
  const std::uint32_t b = region.mark();
  EXPECT_EQ(b, region.used());
  region.allocate<std::uint64_t>(20);  // and grows past the block: marks are offsets, they stay
  const std::uint32_t c = region.mark();
  EXPECT_EQ(c, region.used());
  region.allocate<char>(7);
  region.rewind(c);
  EXPECT_EQ(region.used(), c);
  region.rewind(c);  // twice to one mark is the same
  EXPECT_EQ(region.used(), c);
  region.rewind(b);
  EXPECT_EQ(region.used(), b);
  region.rewind(a);
  EXPECT_EQ(region.used(), 0u);
  region.allocate<char>(100);
  const std::uint32_t d = region.mark();
  region.rewind(0);
  region.trim();  // a mark below the use stays valid across a trim
  region.allocate<char>(100);
  EXPECT_EQ(region.mark(), d);
}

// REQ-00351-1
// @verifies VER-00412-1
TEST(TestRegionRuns, ARewindToAMarkGivesBackEveryPlaceHandedOutAfterIt) {
  Region region(256);
  region.allocate<std::uint32_t>(2);
  const std::uint32_t mark = region.mark();
  const std::uint32_t first = region.allocate<std::uint32_t>(16).bytes;
  region.allocate<std::uint64_t>(4);
  region.rewind(mark);
  EXPECT_EQ(region.used(), mark);
  EXPECT_EQ(region.allocate<std::uint32_t>(16).bytes, first);  // the same place is handed out again
}

// REQ-00352-3 (catalogue M2, M5)
// @verifies VER-00413-2
TEST(TestRegionRuns, ARewindToAMarkAheadStopsInACheckedBuild) {
  Region region(256);
  region.allocate<std::uint32_t>(4);
  DRIFT_EXPECT_MISUSE_ABORTS(region.rewind(region.mark() + 8));
  const std::uint32_t beforeReset = region.mark();
  region.reset();  // a mark from before a reset is ahead after it
  DRIFT_EXPECT_MISUSE_ABORTS(region.rewind(beforeReset));
}

// REQ-00353-1
// @verifies VER-00414-1
TEST(TestRegionRuns, AResetRegionKeepsItsBlockForTheNextRun) {
  Region region(64);
  region.allocate<std::uint64_t>(1000);
  const std::size_t capacity = region.capacity();
  const std::size_t relocations = region.relocations();
  const std::byte* block = region.data();
  region.reset();
  EXPECT_EQ(region.used(), 0u);
  EXPECT_EQ(region.capacity(), capacity);
  EXPECT_EQ(region.data(), block);
  region.allocate<std::uint64_t>(1000);  // the second run fits in the kept block
  EXPECT_EQ(region.relocations(), relocations);
}

// REQ-00354-1
// @verifies VER-00415-1
TEST(TestRegionRuns, TheHighWaterSizesTheNextRunSoItNeverGrows) {
  Region region(64);
  region.allocate<std::uint64_t>(1000);
  region.rewind(0);
  region.allocate<std::uint64_t>(10);
  EXPECT_EQ(region.highWater(), 1000u * sizeof(std::uint64_t));  // the most it held, not what it holds
  region.reset();
  EXPECT_EQ(region.highWater(), 1000u * sizeof(std::uint64_t));  // nor does a reset lower it
  Region next(region.highWater());
  next.allocate<std::uint64_t>(1000);
  EXPECT_EQ(next.relocations(), 0u);
}

// REQ-00511-1 (catalogue R6)
// @verifies VER-00571-1
TEST(TestRegionRuns, TheCountersFollowEveryOperation) {
  Region region(64);
  const auto counters = [&region](std::size_t used, std::size_t capacity, std::size_t highWater) {
    EXPECT_EQ(region.used(), used);
    EXPECT_EQ(region.capacity(), capacity);
    EXPECT_EQ(region.highWater(), highWater);
    EXPECT_GE(region.capacity(), region.used());
  };
  counters(0, 64, 0);
  region.allocate<std::uint64_t>(8);
  counters(64, 64, 64);
  EXPECT_EQ(region.relocations(), 0u);
  region.allocate<std::uint64_t>(100);  // to 864: four doublings, one relocation
  counters(864, 1024, 864);
  EXPECT_EQ(region.relocations(), 1u);
  region.rewind(64);
  counters(64, 1024, 864);
  region.reset();
  counters(0, 1024, 864);
  region.allocate<std::uint64_t>();
  region.trim();  // max(estimate, use)
  counters(8, 64, 864);
  const Region copy(region);  // a new region: its own counters
  EXPECT_EQ(copy.used(), 8u);
  EXPECT_EQ(copy.capacity(), 64u);
  EXPECT_EQ(copy.highWater(), 8u);
  EXPECT_EQ(copy.relocations(), 0u);
  const std::size_t relocations = region.relocations();
  const Region moved(std::move(region));  // the counters go with the block
  EXPECT_EQ(moved.used(), 8u);
  EXPECT_EQ(moved.capacity(), 64u);
  EXPECT_EQ(moved.highWater(), 864u);
  EXPECT_EQ(moved.relocations(), relocations);
  EXPECT_EQ(region.used(), 0u);  // NOLINT(bugprone-use-after-move): the design says what the source holds
  EXPECT_EQ(region.capacity(), 0u);
}

// REQ-00360-2
// @verifies VER-00421-2
TEST(TestRegionRuns, AScopedRewindReturnsTheRegionToItsMarkWhenTheScopeEnds) {
  Region region(64);
  region.allocate<std::uint32_t>(3);
  const std::uint32_t before = region.mark();
  {
    RegionRewind outer(region);
    region.allocate<std::uint32_t>(50);  // and grows
    const std::uint32_t middle = region.mark();
    {
      RegionRewind inner(region);
      region.allocate<std::uint64_t>(50);
      EXPECT_GT(region.mark(), middle);
    }
    EXPECT_EQ(region.mark(), middle);
  }
  EXPECT_EQ(region.mark(), before);
  static_assert(!std::is_copy_constructible<RegionRewind>::value, "one guard, one mark");
  static_assert(std::is_nothrow_destructible<RegionRewind>::value, "it rewinds in any unwinding");
}

// REQ-00360-2 (catalogue M6)
// @verifies VER-00421-2
TEST(TestRegionRuns, AResetUnderALiveRegionRewindStopsInACheckedBuild) {
  Region region(64);
  region.allocate<std::uint32_t>(4);
  const auto resetUnderAGuard = [&region] {
    RegionRewind guard(region);
    region.allocate<std::uint32_t>();
    region.reset();
  };  // the guard rewinds to a mark the reset left behind
  DRIFT_EXPECT_MISUSE_ABORTS(resetUnderAGuard());
}

// ---- zero-filled places

// REQ-00505-1 (D4)
// @verifies VER-00565-1
TEST(TestRegionRuns, APlaceAndItsPaddingAreZeroAfterARewindAndAReset) {
  Region region(64);
  const auto dirty = [&region] {  // every byte of the first 16 written, so stale bytes would show
    const Offset<std::uint64_t> all = region.allocate<std::uint64_t>(2);
    region.at(all)[0] = ~std::uint64_t{0};
    region.at(all)[1] = ~std::uint64_t{0};
  };
  const auto placedAreZero = [&region] {  // a char, seven bytes of padding, then a wide value
    region.allocate<char>();
    const Offset<std::uint64_t> wide = region.allocate<std::uint64_t>();
    EXPECT_EQ(wide.bytes, 8u);
    EXPECT_EQ(*region.at(wide), 0u);
    for (std::size_t b = 0; b < 8; ++b) EXPECT_EQ(region.data()[b], std::byte{0}) << b;  // the char and its padding
  };
  const std::uint32_t mark = region.mark();
  dirty();
  region.rewind(mark);
  placedAreZero();
  region.rewind(mark);
  dirty();
  region.reset();
  placedAreZero();
  region.reset();
  region.allocate<char>(64);  // and the part a growth adds
  const Offset<std::uint64_t> grown = region.allocate<std::uint64_t>(30);
  for (int i = 0; i < 30; ++i) EXPECT_EQ(region.at(grown)[i], 0u);
}

// REQ-00505-1
// @verifies VER-00565-1
TEST(TestRegionRuns, TwoRegionsBuiltByTheSameOperationsHoldTheSameBytes) {
  const auto build = [](Region& r) {
    r.allocate<char>(3);
    *r.at(r.allocate<std::uint64_t>()) = 9;
    const std::uint32_t m = r.mark();
    r.allocate<std::uint32_t>(40);
    r.rewind(m);
    r.allocate<std::uint16_t>(5);
  };
  Region a(64);
  Region b(4096);  // another capacity, and what was in it before never shows
  *b.at(b.allocate<std::uint64_t>()) = ~std::uint64_t{0};
  b.allocate<std::uint8_t>(4000);
  b.reset();
  build(a);
  build(b);
  ASSERT_EQ(a.used(), b.used());
  EXPECT_EQ(std::memcmp(a.data(), b.data(), a.used()), 0);
  EXPECT_TRUE(a == b);
}

// ---- copies and moves

// REQ-00380-2 (catalogue L14, L15, R3)
// @verifies VER-00440-2
TEST(TestRegionRuns, ACopyHoldsTheSameValuesAtTheSameOffsetsInABlockOfItsOwn) {
  Region region(128);
  std::vector<Offset<Row>> rows;
  for (std::uint32_t i = 0; i < 50; ++i) {
    rows.push_back(region.allocate<Row>());
    *region.at(rows.back()) = Row{i, i % 3, Offset<std::uint32_t>{}, 0};
  }
  Region snapshot(region);  // a snapshot: the bytes are the values
  for (std::uint32_t i = 0; i < 50; ++i) region.at(rows[i])->id = 1000 + i;  // the original moves on
  region.allocate<std::uint64_t>(500);                                        // and relocates
  for (std::uint32_t i = 0; i < 50; ++i) EXPECT_EQ(snapshot.at(rows[i])->id, i);
  snapshot.at(rows[0])->kind = 77;  // nor does the original see the copy's writes
  EXPECT_EQ(region.at(rows[0])->kind, 0u);
  EXPECT_NE(snapshot.data(), region.data());
  Region assigned(16);
  assigned.allocate<std::uint64_t>(4);
  assigned = snapshot;  // copy-assign replaces what it held
  EXPECT_EQ(assigned.used(), snapshot.used());
  EXPECT_EQ(assigned.at(rows[49])->kind, 49u % 3);
  Region& same = assigned;
  const Seen seen(assigned);
  assigned = same;  // onto itself: nothing changes
  expectAsSeen(assigned, seen);
}

// REQ-00380-2 (catalogue R4)
// @verifies VER-00440-2
TEST(TestRegionRuns, ACopyIsANewRegionWithItsOwnCounters) {
  Region region(256);
  region.allocate<std::uint64_t>(1000);
  region.rewind(800);
  ASSERT_GE(region.relocations(), 1u);
  const Region copy(region);
  EXPECT_EQ(copy.used(), 800u);
  EXPECT_EQ(copy.capacity(), 800u);  // max(estimate, use)
  EXPECT_EQ(copy.highWater(), 800u);  // its use
  EXPECT_EQ(copy.relocations(), 0u);
  region.rewind(100);
  Region assigned(16);
  assigned = region;
  EXPECT_EQ(assigned.capacity(), 256u);  // the estimate it copies is the source's: max(256, 100)
  EXPECT_EQ(assigned.highWater(), 100u);
  EXPECT_EQ(assigned.relocations(), 0u);
}

// REQ-00501-1 (catalogue R1, R2, L17, L18)
// @verifies VER-00561-1
TEST(TestRegionRuns, AMovedRegionKeepsItsValuesAndTheSourceAllocatesAnew) {
  Region source(256);
  const Offset<std::uint32_t> at = source.allocate<std::uint32_t>(4);
  source.at(at)[3] = 42;
  const std::uint32_t* pointer = &source.at(at)[3];
  const std::uint32_t mark = source.mark();
  Region target(std::move(source));
  EXPECT_EQ(target.at(at)[3], 42u);
  EXPECT_EQ(&target.at(at)[3], pointer);  // the block itself was handed over: pointers and marks stay valid
  target.allocate<std::uint32_t>(2);
  target.rewind(mark);
  EXPECT_EQ(target.used(), mark);
  // NOLINTBEGIN(bugprone-use-after-move): the design says what the source holds
  EXPECT_EQ(source.used(), 0u);
  EXPECT_EQ(source.capacity(), 0u);
  EXPECT_EQ(source.data(), nullptr);
  source.rewind(0);              // a rewind to its mark of zero
  source.trim();                 // a trim: no block to give back
  EXPECT_EQ(source.capacity(), 0u);
  const Region copy(source);     // a copy of it is an empty region
  EXPECT_EQ(copy.used(), 0u);
  const Offset<std::uint64_t> fresh = source.allocate<std::uint64_t>();  // a new block from its estimate
  EXPECT_EQ(fresh.bytes, 0u);
  EXPECT_EQ(source.capacity(), 256u);
  EXPECT_EQ(*source.at(fresh), 0u);
  EXPECT_NE(source.data(), target.data());

  Region assigned(1024);
  assigned.allocate<std::uint64_t>(100);  // a block of its own, which the assignment frees (ASan sees a leak otherwise)
  const std::byte* block = target.data();
  assigned = std::move(target);
  EXPECT_EQ(assigned.data(), block);
  EXPECT_EQ(assigned.at(at)[3], 42u);
  EXPECT_EQ(target.data(), nullptr);
  EXPECT_EQ(target.capacity(), 0u);
  // NOLINTEND(bugprone-use-after-move)
}

// REQ-00501-1 (catalogue R3)
// @verifies VER-00561-1
TEST(TestRegionRuns, AMoveOntoItselfChangesNothing) {
  Region region(64);
  *region.at(region.allocate<std::uint32_t>()) = 5;
  const Seen seen(region);
  Region& same = region;
  region = std::move(same);
  expectAsSeen(region, seen);
}

// ---- append, trim, at and equality

// REQ-00506-1
TEST(TestRegionRuns, AnAppendedRegionIsFoundAtTheAnsweredAlignedBase) {
  Region whole(64);
  whole.allocate<char>(5);
  Region part(64);
  const Offset<Row> row = part.allocate<Row>();  // a row pointing into its own region
  const Offset<std::uint32_t> targets = part.allocate<std::uint32_t>(2);
  *part.at(row) = Row{1, 2, targets, 2};
  part.at(targets)[1] = 77;
  const std::uint32_t base = whole.append(part);
  EXPECT_EQ(base % kBlockAlignment, 0u);
  EXPECT_GE(base, 5u);
  EXPECT_EQ(whole.used(), base + part.used());
  const Row& moved = *whole.at(Offset<Row>{base + row.bytes});
  EXPECT_EQ(whole.at(Offset<std::uint32_t>{base + moved.targets.bytes})[1], 77u);  // rebased by the answer
  const Region empty(64);
  const std::uint32_t emptyBase = whole.append(empty);  // an empty one: a base, no bytes
  EXPECT_EQ(emptyBase % kBlockAlignment, 0u);
  EXPECT_EQ(whole.used(), emptyBase);
}

// REQ-00506-1
TEST(TestRegionRuns, ARegionAppendedToItselfAppendsWhatItHeld) {
  Region region(64);
  const Offset<std::uint32_t> values = region.allocate<std::uint32_t>(12);  // 48 bytes: the append must grow it
  for (std::uint32_t i = 0; i < 12; ++i) region.at(values)[i] = i * i;
  const std::vector<std::byte> before = bytesOf(region);
  const std::uint32_t base = region.append(region);
  EXPECT_EQ(base, 64u);
  EXPECT_EQ(region.used(), base + before.size());
  EXPECT_EQ(std::memcmp(region.data() + base, before.data(), before.size()), 0);
  EXPECT_EQ(std::memcmp(region.data(), before.data(), before.size()), 0);
}

// REQ-00506-1
TEST(TestRegionRuns, UnitsAppendedInUnitOrderGiveTheSameBytesWhateverOrderTheyRan) {
  std::vector<Region> ranForward, ranBackward;
  for (std::uint32_t u = 0; u < 6; ++u) ranForward.push_back(unit(u));
  for (std::uint32_t u = 6; u-- > 0;) ranBackward.push_back(unit(u));
  Region a(64), b(64);
  for (std::uint32_t u = 0; u < 6; ++u) a.append(ranForward[u]);
  for (std::uint32_t u = 0; u < 6; ++u) b.append(ranBackward[5 - u]);  // appended in unit order either way
  EXPECT_TRUE(a == b);
  EXPECT_EQ(std::memcmp(a.data(), b.data(), a.used()), 0);
}

// REQ-00507-1
// @verifies VER-00567-1
TEST(TestRegionRuns, ATrimGivesBackTheBlockAboveUseAndEstimate) {
  Region region(256);
  const Offset<std::uint32_t> kept = region.allocate<std::uint32_t>(10);
  region.at(kept)[9] = 3;
  const std::uint32_t mark = region.mark();
  region.allocate<std::uint64_t>(2000);
  region.rewind(mark);
  ASSERT_GT(region.capacity(), 256u);
  region.trim();
  EXPECT_EQ(region.capacity(), 256u);  // max(estimate, use): the estimate here
  EXPECT_EQ(region.at(kept)[9], 3u);   // offsets below the use still name their values
  region.allocate<std::uint64_t>(100);
  const std::size_t use = region.used();
  region.trim();
  EXPECT_EQ(region.capacity(), use);  // the use, when it is the larger
  const std::size_t capacity = region.capacity();
  region.trim();  // already as small as it may be: nothing to give back
  EXPECT_EQ(region.capacity(), capacity);
  EXPECT_EQ(region.at(kept)[9], 3u);
}

// REQ-00508-1 (catalogue L8, SE3)
// @verifies VER-00568-1
TEST(TestRegionRuns, AnOffsetPastWhatItHoldsStopsInACheckedBuild) {
  Region region(256);
  region.allocate<std::uint32_t>(2);
  const std::uint32_t mark = region.mark();
  const Offset<std::uint64_t> stale = region.allocate<std::uint64_t>();
  region.rewind(mark);
  DRIFT_EXPECT_MISUSE_ABORTS(region.at(stale));  // taken before a rewind
  DRIFT_EXPECT_MISUSE_ABORTS(region.at(Offset<std::uint32_t>{static_cast<std::uint32_t>(region.used())}));
  DRIFT_EXPECT_MISUSE_ABORTS(region.at(Offset<std::uint64_t>{4}));  // starts inside, ends past the use
  DRIFT_EXPECT_MISUSE_ABORTS(region.at(Offset<std::uint32_t>{}));   // no place
  struct Wide {
    std::uint64_t value[4];
  };
  DRIFT_EXPECT_MISUSE_ABORTS(region.at(Offset<Wide>{0}));  // a value wider than all the region holds
  const Region& readOnly = region;
  DRIFT_EXPECT_MISUSE_ABORTS(readOnly.at(stale));
}

// REQ-00509-1
// @verifies VER-00569-1
TEST(TestRegionRuns, RegionsWithTheSameUsedBytesAreEqualWhateverTheirCapacity) {
  Region small(64), large(8192);
  large.allocate<std::uint64_t>(900);
  large.reset();  // another capacity, other counters
  *small.at(small.allocate<std::uint32_t>()) = 11;
  *large.at(large.allocate<std::uint32_t>()) = 11;
  EXPECT_TRUE(small == large);
  EXPECT_FALSE(small != large);
  *large.at(Offset<std::uint32_t>{0}) = 12;  // one byte apart
  EXPECT_FALSE(small == large);
  EXPECT_TRUE(small != large);
  *large.at(Offset<std::uint32_t>{0}) = 11;
  large.allocate<std::uint32_t>();  // the same prefix, one longer
  EXPECT_FALSE(small == large);
  EXPECT_TRUE(Region(64) == Region(4096));  // two empty regions
}
