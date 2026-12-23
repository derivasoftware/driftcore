// Region against its std:: reference model, at random (REQ-00507-1; MEMORY-TEST-CATALOGUE.md section 8): seeded and
// reproducible (DRIFT_PROPERTY_SEED, DRIFT_PROPERTY_STEPS for the nightly millions), a failure shrunk and printed with
// its seed, every seed once found failing kept in seeds/region.txt. The same driver is the fuzz target fuzz_region.
#include <gtest/gtest.h>

#include "../../../../support/memory/RegionDriver.hpp"

namespace {

using drift::core::test::RegionDriver;
using drift::core::test::run;
using drift::core::test::seedsIn;
using drift::core::test::Settings;

class TestRegionModel : public ::testing::Test {};

// @verifies VER-00572-1
TEST_F(TestRegionModel, RandomOperationsMatchTheReferenceModel) {
  EXPECT_EQ(run<RegionDriver>(Settings::fromEnv()), "");
  for (const Settings& s : seedsIn(DRIFTCORE_SOURCE_DIR "/tests/integration/drift/core/memory/seeds/region.txt"))
    EXPECT_EQ(run<RegionDriver>(s), "") << "kept seed " << s.seed;
}

}  // namespace
