// Strings against its std:: reference model, at random (the Strings' property requirement; MEMORY-TEST-CATALOGUE.md section 8): seeded and
// reproducible (DRIFT_PROPERTY_SEED, DRIFT_PROPERTY_STEPS for the nightly millions), a failure shrunk and printed with
// its seed, every seed once found failing kept in seeds/strings.txt. The same driver is the fuzz target fuzz_strings.
#include <gtest/gtest.h>

// written ahead of the code (the memory module's redesign): until Strings.hpp exists, the fixture says so and skips

#include "../../../../support/memory/StringsDriver.hpp"

namespace {

using drift::core::test::StringsDriver;
using drift::core::test::run;
using drift::core::test::seedsIn;
using drift::core::test::Settings;

class TestStringsModel : public ::testing::Test {};

// @verifies VER-00607-1
TEST_F(TestStringsModel, RandomOperationsMatchAHashMap) {
  EXPECT_EQ(run<StringsDriver>(Settings::fromEnv()), "");
  for (const Settings& s : seedsIn(DRIFTCORE_SOURCE_DIR "/tests/integration/drift/core/memory/seeds/strings.txt"))
    EXPECT_EQ(run<StringsDriver>(s), "") << "kept seed " << s.seed;
}
// @verifies VER-00644-1
TEST_F(TestStringsModel, TheTableStaysUnderThreeQuartersFullAfterEveryStep) {
  // the driver checks it after every step (StringsDriver::invariants); a run long enough to rehash/resize many times
  Settings s = Settings::fromEnv(20000);
  s.verifyEvery = 1;
  EXPECT_EQ(run<StringsDriver>(s), "");
}

}  // namespace
