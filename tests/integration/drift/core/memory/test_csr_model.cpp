// Csr against its std:: reference model, at random (the Csr's property requirement; MEMORY-TEST-CATALOGUE.md section 8): seeded and
// reproducible (DRIFT_PROPERTY_SEED, DRIFT_PROPERTY_STEPS for the nightly millions), a failure shrunk and printed with
// its seed, every seed once found failing kept in seeds/csr.txt. The same driver is the fuzz target fuzz_csr.
#include <gtest/gtest.h>

// written ahead of the code (the memory module's redesign): until Csr.hpp exists, the fixture says so and skips
#if __has_include("drift/core/memory/Csr.hpp")

#include "../../../../support/memory/CsrDriver.hpp"

namespace {

using drift::core::test::CsrDriver;
using drift::core::test::run;
using drift::core::test::seedsIn;
using drift::core::test::Settings;

class TestCsrModel : public ::testing::Test {};

TEST_F(TestCsrModel, RandomRelationsMatchAListOfLists) {
  EXPECT_EQ(run<CsrDriver>(Settings::fromEnv(5000)), "");  // each step a whole relation: thousands
  for (const Settings& s : seedsIn(DRIFTCORE_SOURCE_DIR "/tests/integration/drift/core/memory/seeds/csr.txt"))
    EXPECT_EQ(run<CsrDriver>(s), "") << "kept seed " << s.seed;
}

}  // namespace

#else
TEST(TestCsrModel, WaitsForTheDesignedHeader) { GTEST_SKIP() << "drift/core/memory/Csr.hpp is not written yet"; }
#endif
