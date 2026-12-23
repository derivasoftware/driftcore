// Every precondition and every limit of the memory module (the constraints on checks and on ids; catalogue LM1-LM11,
// SE3): a misuse stops a checked build, a limit throws LimitExceeded in every build, and no type hands out none().
// @verifies VER-00642-1
#include <gtest/gtest.h>

#include <cstdint>
#include <memory_resource>
#include <string>

#include "drift/core/memory/Arena.hpp"
#include "drift/core/memory/Bitset.hpp"
#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Csr.hpp"
#include "drift/core/memory/LimitExceeded.hpp"
#include "drift/core/memory/Region.hpp"
#include "drift/core/memory/Strings.hpp"
#include "drift/core/memory/WorkerArenas.hpp"
#include "../../../../unit/drift/core/memory/memory_test_build.hpp"
#include "../../../../unit/drift/core/memory/memory_test_seam.hpp"

using namespace drift::core::memory;
using drift::core::memory::testing::Seam;

TEST(TestLimitsRuns, EveryPreconditionStopsInACheckedBuild) {
#ifdef DRIFT_MEMORY_CHECKS
  Region region(64);
  region.allocate<std::uint32_t>(2);
  EXPECT_DEATH(static_cast<void>(region.at(Offset<std::uint64_t>{4})), "Region::at");
  EXPECT_DEATH(region.rewind(64), "Region::rewind");
  Column<std::uint32_t> rows;
  rows.push(1);
  EXPECT_DEATH(static_cast<void>(rows[1]), "Column::operator\\[\\]");
  EXPECT_DEATH(rows.truncate(2), "Column::truncate");
  EXPECT_DEATH(rows.append(rows.data(), 2), "Column::append");
  Strings names;
  EXPECT_DEATH(static_cast<void>(names.view(0)), "Strings::view");
  Csr csr;
  EXPECT_DEATH(static_cast<void>(csr.targets(0)), "Csr::targets");
  Bitset set(10);
  Bitset other(11);
  EXPECT_DEATH(set.set(10), "Bitset::set");
  EXPECT_DEATH(set.clear(10), "Bitset::clear");
  EXPECT_DEATH(static_cast<void>(set.test(10)), "Bitset::test");
  EXPECT_DEATH(set.unite(other), "Bitset::unite");
  EXPECT_DEATH(set.intersect(other), "Bitset::intersect");
  EXPECT_DEATH(set.subtract(other), "Bitset::subtract");
  Arena arena(256);
  const ArenaMark ahead{0, 128};
  EXPECT_DEATH(arena.rewind(ahead), "Arena::rewind");
  volatile std::size_t three = 3;  // read at run time: the compiler warns about a constant that is no power of two
  EXPECT_DEATH(static_cast<void>(arena.allocate(8, three)), "Arena::allocate");
  static_cast<void>(arena.allocate(8, 8));
  EXPECT_DEATH(arena.trim(), "Arena::trim");
  WorkerArenas workers(2, 256);
  EXPECT_DEATH(static_cast<void>(workers.of(2)), "WorkerArenas::of");
#else
  GTEST_SKIP() << "a misuse is checked only when DRIFT_MEMORY_CHECKS is on";
#endif
}

TEST(TestLimitsRuns, EveryLimitThrowsInEveryBuild) {
  // what every build reaches without the seam
  Region region(64);
  try {
    region.allocate<std::uint64_t>(SIZE_MAX / 8 + 1);
    ADD_FAILURE() << "Region: no LimitExceeded";
  } catch (const LimitExceeded& e) {
    EXPECT_EQ(e.type(), "Region");
  }
  Column<std::uint8_t> bytes;
  try {
    bytes.append(std::size_t{1} << 32, 0);
    ADD_FAILURE() << "Column: no LimitExceeded";
  } catch (const LimitExceeded& e) {
    EXPECT_EQ(e.type(), "Column");
  }
  Csr csr;
  const Column<std::uint32_t> none;
  try {
    csr.build(0xFFFFFFFFu, none, none);  // one node more than nodes + 1 offsets can hold
    ADD_FAILURE() << "Csr: no LimitExceeded";
  } catch (const LimitExceeded& e) {
    EXPECT_EQ(e.type(), "Csr");
  }
  // the limits a test can only reach with the seam lowering them
  if (DRIFT_TEST_SEAM) {
    Seam seam;
    seam.lowerReach("Strings names", 2);
    Strings names;
    names.intern("a");
    names.intern("b");
    EXPECT_THROW(names.intern("c"), LimitExceeded);
    seam.lowerReach("Strings bytes", 4);
    Strings texts;
    EXPECT_THROW(texts.intern("hello"), LimitExceeded);
    seam.lowerReach("Bitset", 100);
    EXPECT_THROW(Bitset(101), LimitExceeded);
  }
}

// @verifies VER-00639-1
TEST(TestLimitsRuns, NoTypeHandsOutTheReservedNone) {
  DRIFT_REQUIRE_SEAM();
  Seam seam;
  seam.lowerReach("Column", 5);
  Column<std::uint32_t> rows;
  for (std::uint32_t i = 0; i < 5; ++i) EXPECT_NE(rows.push(i), 0xFFFFFFFFu);
  EXPECT_THROW(rows.push(5), LimitExceeded);  // the last valid index handed out, none() never
  BlockSource::restore();
  seam.lowerReach("Strings names", 3);
  Strings names;
  for (int i = 0; i < 3; ++i) EXPECT_NE(names.intern("n" + std::to_string(i)), Strings::none());
  EXPECT_THROW(names.intern("n3"), LimitExceeded);
  EXPECT_EQ(names.find("n9"), Strings::none());  // none() names only absence
  Region region(64);
  EXPECT_FALSE(region.allocate<std::uint32_t>(0).valid());  // no place: the one use of noPlace()
  EXPECT_NE(region.allocate<std::uint32_t>(1).bytes, Offset<std::uint32_t>::noPlace());
}
