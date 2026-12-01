// Strings against its std:: reference model, at random (the Strings' property requirement; MEMORY-TEST-CATALOGUE.md section 8): seeded and
// reproducible (DRIFT_PROPERTY_SEED, DRIFT_PROPERTY_STEPS for the nightly millions), a failure shrunk and printed with
// its seed, every seed once found failing kept in seeds/strings.txt. The same driver is the fuzz target fuzz_strings.
#include <gtest/gtest.h>

// written ahead of the code (the memory module's redesign): until Strings.hpp exists, the fixture says so and skips
#if __has_include("drift/core/memory/Strings.hpp")

#include "../../../../support/memory/StringsDriver.hpp"

namespace {

using drift::core::test::StringsDriver;
using drift::core::test::run;
using drift::core::test::seedsIn;
using drift::core::test::Settings;

class TestStringsModel : public ::testing::Test {};

TEST_F(TestStringsModel, MillionsOfRandomOperationsMatchAHashMap) {
  EXPECT_EQ(run<StringsDriver>(Settings::fromEnv()), "");
  for (const Settings& s : seedsIn(DRIFTCORE_SOURCE_DIR "/tests/integration/drift/core/memory/seeds/strings.txt"))
    EXPECT_EQ(run<StringsDriver>(s), "") << "kept seed " << s.seed;
}
TEST_F(TestStringsModel, TheTableStaysUnderThreeQuartersFullAfterEveryStep) {
  // the driver checks it after every step (StringsDriver::invariants); a run long enough to rehash/resize many times
  Settings s = Settings::fromEnv(20000);
  s.verifyEvery = 1;
  EXPECT_EQ(run<StringsDriver>(s), "");
}

}  // namespace

#else
TEST(TestStringsModel, WaitsForTheDesignedHeader) { GTEST_SKIP() << "drift/core/memory/Strings.hpp is not written yet"; }
#endif
