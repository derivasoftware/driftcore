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
#include <string_view>
#include <utility>
#include <vector>

#include "../../../../unit/drift/core/memory/memory_test_build.hpp"
#include "../../../../unit/drift/core/memory/memory_test_seam.hpp"
#include "drift/core/memory/Arena.hpp"
#include "drift/core/memory/Bitset.hpp"
#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Csr.hpp"
#include "drift/core/memory/LimitExceeded.hpp"
#include "drift/core/memory/Offset.hpp"
#include "drift/core/memory/Region.hpp"
#include "drift/core/memory/Rewind.hpp"
#include "drift/core/memory/Strings.hpp"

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

// a Column, Strings, Csr or Bitset as what it answers and its counters, to find it unchanged after a failure (w2:p24)
struct ColumnSeen {
  explicit ColumnSeen(const Column<std::uint32_t>& c)
      : rows(c.data(), c.data() + c.size()), data(c.data()), capacity(c.capacityRows()), relocations(c.relocations()) {}
  bool operator==(const ColumnSeen& o) const {
    return rows == o.rows && data == o.data && capacity == o.capacity && relocations == o.relocations;
  }
  bool matches(const Column<std::uint32_t>& c) const { return ColumnSeen(c) == *this; }
  std::vector<std::uint32_t> rows;
  const std::uint32_t* data;
  std::size_t capacity, relocations;
};
struct StringsSeen {
  explicit StringsSeen(const Strings& s) : size(s.size()), bytes(s.blobBytes()), slots(s.slotCount()) {
    for (Strings::NameId id = 0; id < s.size(); ++id) texts.emplace_back(s.view(id));
  }
  // as it was: the counts first, and the texts only when they agree (a half-assigned table's views read past its blob)
  bool matches(const Strings& s) const {
    return s.size() == size && s.blobBytes() == bytes && s.slotCount() == slots && StringsSeen(s) == *this && foundIn(s);
  }
  bool operator==(const StringsSeen& o) const { return texts == o.texts && bytes == o.bytes && slots == o.slots; }
  bool foundIn(const Strings& s) const {  // every text still found at its id: the table as well as the columns
    for (std::size_t id = 0; id < texts.size(); ++id)
      if (s.find(texts[id]) != id) return false;
    return true;
  }
  std::uint32_t size;
  std::vector<std::string> texts;
  std::size_t bytes, slots;
};
struct CsrSeen {
  explicit CsrSeen(const Csr& c) : nodes(c.nodes()), edges(c.edges()), relocations(c.relocations()) {
    // read the lists only when the counts agree: a half-assigned Csr's offsets point past its targets
    if (std::size_t{nodes} == 0 || c.targets(nodes - 1).end() <= c.targets(0).begin() + edges)
      for (std::uint32_t n = 0; n < nodes; ++n) lists.emplace_back(c.targets(n).begin(), c.targets(n).end());
  }
  // what it answers; its relocation count may rise when a build reserves its first columns and fails on a later one
  // (the relation is intact: reported to w2:p3 as a wording point of CST-00050-1)
  bool operator==(const CsrSeen& o) const { return nodes == o.nodes && edges == o.edges && lists == o.lists; }
  bool matches(const Csr& c) const { return c.nodes() == nodes && c.edges() == edges && CsrSeen(c) == *this; }
  std::uint32_t nodes, edges;
  std::vector<std::vector<std::uint32_t>> lists;
  std::size_t relocations;
};
struct BitsetSeen {
  explicit BitsetSeen(const Bitset& b) : size(b.size()), relocations(b.relocations()) {
    b.forEach([this](std::uint32_t id) { members.push_back(id); });
  }
  bool operator==(const BitsetSeen& o) const {
    return members == o.members && size == o.size && relocations == o.relocations;
  }
  bool matches(const Bitset& b) const { return BitsetSeen(b) == *this; }
  std::vector<std::uint32_t> members;
  std::uint32_t size;
  std::size_t relocations;
};

// an operation on an object `make` builds, its nth block failed: the object as it was (`Seen`); 0 runs it unfailed
// and answers the blocks it took
template <class Object, class Seen>
std::function<std::size_t(Seam&, std::size_t)> onObject(std::function<Object()> make,
                                                        std::function<void(Object&)> op) {
  return [make, op](Seam& seam, std::size_t nth) -> std::size_t {
    Object object = make();
    const Seen seen(object);
    const std::size_t before = seam.taken();
    seam.failAt(nth);
    if (nth == 0) {
      op(object);
      return seam.taken() - before;
    }
    EXPECT_THROW(op(object), std::bad_alloc) << "block " << nth;
    seam.failAt(0);
    EXPECT_TRUE(seen.matches(object)) << "block " << nth;
    return 0;
  };
}

// a copy-assign over an object `make` builds, from a larger one `source` builds before: each block the assign takes,
// failed in turn, leaves the target as it was (the strong guarantee, CST-00050-1)
template <class Object, class Seen>
void assignFailsCleanly(std::function<Object()> make, std::function<Object()> source, const std::string& name) {
  SCOPED_TRACE(name);
  Seam seam;
  std::size_t takes = 0;
  {
    Object target = make();
    const Object from = source();
    const std::size_t before = seam.taken();
    target = from;
    takes = seam.taken() - before;
  }
  ASSERT_GE(takes, 1u) << "the assign takes no block: a test that fails none proves nothing";
  for (std::size_t n = 1; n <= takes; ++n) {
    Object target = make();
    const Object from = source();
    const Seen seen(target);
    seam.failAt(n);
    EXPECT_THROW(target = from, std::bad_alloc) << "block " << n << " of " << takes;
    seam.failAt(0);
    EXPECT_TRUE(seen.matches(target)) << "block " << n << " of " << takes;
  }
}

Column<std::uint32_t> fullColumn() {  // at its capacity: the next row relocates
  Column<std::uint32_t> c(4);
  while (c.size() < c.capacityRows()) c.push(c.size() * 10);
  return c;
}
Column<std::uint32_t> columnOf(const std::vector<std::uint32_t>& values) {
  Column<std::uint32_t> c;
  c.append(values.data(), values.size());
  return c;
}
Strings someNames() {
  Strings s(4, 16);
  for (int i = 0; i < 3; ++i) s.intern("name" + std::to_string(i));
  return s;
}
Strings manyNames() {
  Strings s(4, 16);
  for (int i = 0; i < 300; ++i) s.intern("other" + std::to_string(i) + std::string(40, 'x'));
  return s;
}
Csr smallCsr() {
  Csr c;
  c.build(3, columnOf({0, 2}), columnOf({1, 0}));
  return c;
}
Bitset someMembers() {
  Bitset b(70);
  b.set(3);
  b.set(69);
  return b;
}

// every N a run of `operation` takes a block for, failed in turn, each leaving the object as it was; then once unfailed
void failEachBlockOf(const std::function<std::size_t(Seam&, std::size_t)>& operation, const std::string& name) {
  SCOPED_TRACE(name);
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
  // Column (w2:p24): each operation that grows the block, from a column at its capacity
  using C = Column<std::uint32_t>;
  failEachBlockOf(onObject<C, ColumnSeen>(fullColumn, [](C& c) { c.push(1); }), "Column::push");
  failEachBlockOf(onObject<C, ColumnSeen>(fullColumn, [](C& c) { c.push(c[0]); }), "Column::push(own row)");
  failEachBlockOf(onObject<C, ColumnSeen>(fullColumn, [](C& c) { c.append(500, 7u); }), "Column::append(n, value)");
  failEachBlockOf(onObject<C, ColumnSeen>(fullColumn, [](C& c) { c.append(c.data(), c.size()); }),
                  "Column::append(own rows)");
  failEachBlockOf(onObject<C, ColumnSeen>(fullColumn,
                                          [](C& c) {
                                            const std::vector<std::uint32_t> outside(300, 5);
                                            c.append(outside.data(), outside.size());
                                          }),
                  "Column::append(rows)");
  failEachBlockOf(onObject<C, ColumnSeen>(fullColumn, [](C& c) { c.reserve(5000); }), "Column::reserve");
  failEachBlockOf(onObject<C, ColumnSeen>(fullColumn, [](C& c) { const C copy(c); }), "Column(const Column&)");
  assignFailsCleanly<C, ColumnSeen>(fullColumn, [] { return columnOf(std::vector<std::uint32_t>(900, 3)); },
                                    "Column::operator=");
  // Strings: an intern that grows, one of its own text, an absorb, a copy and a copy-assign
  {  // one intern, failed at each block: the table and the columns stay as they were and every name is found
    Seam seam;
    for (std::size_t n = 1;; ++n) {
      Strings s = someNames();
      const StringsSeen seen(s);
      seam.failAt(n);
      try {
        s.intern(std::string(5000, 'y'));
      } catch (const std::bad_alloc&) {
        seam.failAt(0);
        EXPECT_TRUE(seen.matches(s)) << n;
        continue;
      }
      seam.failAt(0);
      EXPECT_GE(n, 2u) << "an intern that grows the blob takes a block";
      break;
    }
  }
  failEachBlockOf(onObject<Strings, StringsSeen>(someNames,
                                                 [](Strings& s) { s.intern(std::string(s.view(0)) + std::string(300, '+')); }),
                  "Strings::intern(own text)");
  failEachBlockOf(onObject<Strings, StringsSeen>(someNames,
                                                 [](Strings& s) {
                                                   const Strings other = manyNames();
                                                   s.absorb(other);
                                                 }),
                  "Strings::absorb");
  failEachBlockOf(onObject<Strings, StringsSeen>(someNames, [](Strings& s) { const Strings copy(s); }),
                  "Strings(const Strings&)");
  // Csr: a build larger than the last, a copy and a copy-assign
  failEachBlockOf(onObject<Csr, CsrSeen>(smallCsr,
                                         [](Csr& c) {
                                           std::vector<std::uint32_t> from(3000), to(3000);
                                           for (std::uint32_t i = 0; i < 3000; ++i) {
                                             from[i] = i % 500;
                                             to[i] = i;
                                           }
                                           c.build(500, columnOf(from), columnOf(to));
                                         }),
                  "Csr::build");
  failEachBlockOf(onObject<Csr, CsrSeen>(smallCsr, [](Csr& c) { const Csr copy(c); }), "Csr(const Csr&)");
  // Bitset: a resize larger, a copy and a copy-assign
  failEachBlockOf(onObject<Bitset, BitsetSeen>(someMembers, [](Bitset& b) { b.resize(100000); }), "Bitset::resize");
  failEachBlockOf(onObject<Bitset, BitsetSeen>(someMembers, [](Bitset& b) { const Bitset copy(b); }),
                  "Bitset(const Bitset&)");
  assignFailsCleanly<Bitset, BitsetSeen>(someMembers, [] { return Bitset(100000); }, "Bitset::operator=");
}

// RED on dev/mem-impl eca8f23, reported to w2:p3 (CST-00050-1, catalogue E1-E5): Strings and Csr take the implicit
// copy-assign, which copies their columns one by one; a block failed after the first leaves the target half assigned
// (Strings: one table's blob with the other's ids and slots, its own names no longer found; Csr: another relation's
// offsets over this one's targets, so a read of the targets runs past them). Column and Bitset hold one block each and
// are all or nothing (in the test above).
TEST(TestFailuresRuns, ACopyAssignOfStringsOrCsrLeavesTheTargetAsItWasWhenABlockFails) {
  DRIFT_REQUIRE_SEAM();
  assignFailsCleanly<Strings, StringsSeen>(someNames, manyNames, "Strings::operator=");
  assignFailsCleanly<Csr, CsrSeen>(smallCsr,
                                   [] {
                                     Csr larger;
                                     larger.build(400, columnOf(std::vector<std::uint32_t>(2000, 9)),
                                                  columnOf(std::vector<std::uint32_t>(2000, 1)));
                                     return larger;
                                   },
                                   "Csr::operator=");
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
  volatile std::size_t three = 3;  // read at run time: Clang warns about a constant alignment that is no power of two
  DRIFT_EXPECT_MISUSE_SAYS(static_cast<void>(arena.allocate(8, three)), "Arena.*allocate");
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
  // Column, Strings, Csr and Bitset (w2:p24), each with its type and operation
  Column<std::uint32_t> column(64);
  column.append(10, 1u);
  DRIFT_EXPECT_MISUSE_SAYS(static_cast<void>(column[10]), "Column::operator\\[\\]");
  DRIFT_EXPECT_MISUSE_SAYS(static_cast<void>(static_cast<const Column<std::uint32_t>&>(column)[10]),
                           "Column::operator\\[\\]");
  DRIFT_EXPECT_MISUSE_SAYS(column.truncate(11), "Column::truncate");
  DRIFT_EXPECT_MISUSE_SAYS(column.append(column.data() + 8, 4), "Column::append");   // runs past the rows
  DRIFT_EXPECT_MISUSE_SAYS(column.append(column.data() + 20, 2), "Column::append");  // the spare room
  Strings strings;
  strings.intern("one");
  DRIFT_EXPECT_MISUSE_SAYS(static_cast<void>(strings.view(1)), "Strings::view");
  DRIFT_EXPECT_MISUSE_SAYS(static_cast<void>(strings.view(Strings::none())), "Strings::view");
  Csr csr;
  csr.build(2, Column<std::uint32_t>(), Column<std::uint32_t>());
  DRIFT_EXPECT_MISUSE_SAYS(static_cast<void>(csr.targets(2)), "Csr::targets");
  Bitset bitset(65);
  DRIFT_EXPECT_MISUSE_SAYS(bitset.set(65), "Bitset::set");
  DRIFT_EXPECT_MISUSE_SAYS(bitset.clear(65), "Bitset::clear");
  DRIFT_EXPECT_MISUSE_SAYS(static_cast<void>(bitset.test(65)), "Bitset::test");
  DRIFT_EXPECT_MISUSE_SAYS(bitset.unite(Bitset(64)), "Bitset::unite");
  DRIFT_EXPECT_MISUSE_SAYS(bitset.intersect(Bitset(64)), "Bitset::intersect");
  DRIFT_EXPECT_MISUSE_SAYS(bitset.subtract(Bitset(64)), "Bitset::subtract");
  bitset.set(3);
  DRIFT_EXPECT_MISUSE_SAYS(bitset.forEach([&bitset](std::uint32_t) { bitset.set(4); }), "Bitset::forEach");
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
  // Column, Strings, Csr and Bitset (w2:p24), each naming its own type, its limit and the request
  const auto expectNamed = [](const std::function<void()>& op, const char* type, std::size_t limit,
                              std::size_t requested) {
    try {
      op();
      ADD_FAILURE() << type << ": no LimitExceeded";
    } catch (const LimitExceeded& exceeded) {
      EXPECT_EQ(exceeded.type(), type);
      EXPECT_EQ(exceeded.limit(), limit) << type;
      EXPECT_EQ(exceeded.requested(), requested) << type;
      EXPECT_NE(std::string(exceeded.what()).find(type), std::string::npos) << type;
    }
  };
  Column<std::uint64_t> wide;  // a count whose bytes wrap size_t, in every build
  const std::size_t wraps = SIZE_MAX / sizeof(std::uint64_t) + 2;
  expectNamed([&wide, wraps] { wide.reserve(wraps); }, "Column", BlockSource::reach(Reach::ColumnRows), wraps);
  if (DRIFT_TEST_SEAM) {  // one kind lowered at a time: a Strings or a Csr is made of Columns
    {
      Seam seam;
      seam.lowerReach("Column", 10);
      Column<std::uint32_t> rows(4);
      rows.append(10, 1u);
      expectNamed([&rows] { rows.push(2); }, "Column", 10, 11);
    }
    {
      Seam seam;
      seam.lowerReach("Strings names", 2);
      Strings names;
      names.intern("a");
      names.intern("b");
      expectNamed([&names] { names.intern("c"); }, "Strings names", 2, 3);
    }
    {
      Seam seam;
      seam.lowerReach("Strings bytes", 4);
      Strings bytes;
      bytes.intern("abc");
      expectNamed([&bytes] { bytes.intern("de"); }, "Strings bytes", 4, 5);
    }
    {
      Seam seam;
      seam.lowerReach("Csr", 5);
      Csr csr;
      expectNamed([&csr] { csr.build(6, Column<std::uint32_t>(), Column<std::uint32_t>()); }, "Csr", 5, 6);
    }
    {
      Seam seam;
      seam.lowerReach("Bitset", 100);
      Bitset set(100);
      expectNamed([&set] { set.resize(101); }, "Bitset", 100, 101);
    }
  }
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
  // Column, Strings, Csr and Bitset (w2:p24): reads, views, truncates, counters, moves
  using C = Column<std::uint32_t>;
  C column;
  const C& constColumn = column;
  static_assert(noexcept(column[0]) && noexcept(constColumn[0]) && noexcept(column.data()) &&
                    noexcept(constColumn.data()),
                "Column's reads");
  static_assert(noexcept(column.truncate(0)) && noexcept(column.reset()), "Column's truncate and reset");
  static_assert(noexcept(column.size()) && noexcept(column.empty()) && noexcept(column.capacityRows()) &&
                    noexcept(column.highWaterRows()) && noexcept(column.relocations()),
                "Column's counters");
  static_assert(std::is_nothrow_move_constructible<C>::value && std::is_nothrow_move_assignable<C>::value &&
                    std::is_nothrow_destructible<C>::value,
                "Column's moves");
  Strings strings;
  // find's own promise, asked of a string_view: libc++ does not promise a C string's conversion to one (DS-913)
  static_assert(noexcept(strings.find(std::string_view{})) && noexcept(strings.view(0)), "Strings' find and view");
  static_assert(noexcept(strings.size()) && noexcept(strings.blobBytes()) && noexcept(strings.slotCount()) &&
                    noexcept(strings.reset()) && noexcept(Strings::none()),
                "Strings' counters and reset");
  static_assert(std::is_nothrow_move_constructible<Strings>::value && std::is_nothrow_move_assignable<Strings>::value &&
                    std::is_nothrow_destructible<Strings>::value,
                "Strings' moves");
  Csr csr;
  static_assert(noexcept(csr.targets(0)) && noexcept(csr.nodes()) && noexcept(csr.edges()) &&
                    noexcept(csr.relocations()) && noexcept(csr.reset()),
                "Csr's reads, counters and reset");
  static_assert(std::is_nothrow_move_constructible<Csr>::value && std::is_nothrow_move_assignable<Csr>::value &&
                    std::is_nothrow_destructible<Csr>::value,
                "Csr's moves");
  Bitset bitset;
  static_assert(noexcept(bitset.set(0)) && noexcept(bitset.clear(0)) && noexcept(bitset.test(0)), "Bitset's ids");
  static_assert(noexcept(bitset.count()) && noexcept(bitset.size()) && noexcept(bitset.relocations()), "counters");
  static_assert(noexcept(bitset.unite(bitset)) && noexcept(bitset.intersect(bitset)) &&
                    noexcept(bitset.subtract(bitset)),
                "Bitset's algebra takes no memory");
  static_assert(noexcept(bitset == bitset) && noexcept(bitset != bitset), "Bitset's equality");
  static_assert(std::is_nothrow_move_constructible<Bitset>::value && std::is_nothrow_move_assignable<Bitset>::value &&
                    std::is_nothrow_destructible<Bitset>::value,
                "Bitset's moves");
  SUCCEED();
}
