// Bitset against its std:: reference model, at random (the Bitset's property requirement; MEMORY-TEST-CATALOGUE.md section 8): seeded and
// reproducible (DRIFT_PROPERTY_SEED, DRIFT_PROPERTY_STEPS for the nightly millions), a failure shrunk and printed with
// its seed, every seed once found failing kept in seeds/bitset.txt. The same driver is the fuzz target fuzz_bitset.
#include <gtest/gtest.h>

// written ahead of the code (the memory module's redesign): until Bitset.hpp exists, the fixture says so and skips
#if __has_include("drift/core/memory/Bitset.hpp")

#include "../../../../support/memory/BitsetDriver.hpp"

namespace {

using drift::core::test::BitsetDriver;
using drift::core::test::run;
using drift::core::test::seedsIn;
using drift::core::test::Settings;

class TestBitsetModel : public ::testing::Test {};

TEST_F(TestBitsetModel, MillionsOfRandomOperationsMatchAVectorOfBool) {
  EXPECT_EQ(run<BitsetDriver>(Settings::fromEnv()), "");
  for (const Settings& s : seedsIn(DRIFTCORE_SOURCE_DIR "/tests/integration/drift/core/memory/seeds/bitset.txt"))
    EXPECT_EQ(run<BitsetDriver>(s), "") << "kept seed " << s.seed;
}
TEST_F(TestBitsetModel, TheBitsPastTheSizeStayClearAfterEveryStep) {
  // the driver checks it after every step (BitsetDriver::invariants); a run long enough to rehash/resize many times
  Settings s = Settings::fromEnv(20000);
  s.verifyEvery = 1;
  EXPECT_EQ(run<BitsetDriver>(s), "");
}

}  // namespace

#else
TEST(TestBitsetModel, WaitsForTheDesignedHeader) { GTEST_SKIP() << "drift/core/memory/Bitset.hpp is not written yet"; }
#endif
