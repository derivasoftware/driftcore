// Arena against its std:: reference model, at random (REQ-00514-1; MEMORY-TEST-CATALOGUE.md section 8): seeded and
// reproducible (DRIFT_PROPERTY_SEED, DRIFT_PROPERTY_STEPS for the nightly millions), a failure shrunk and printed with
// its seed, every seed once found failing kept in seeds/arena.txt. The same driver is the fuzz target fuzz_arena.
#include <gtest/gtest.h>

#include "../../../../support/memory/ArenaDriver.hpp"

namespace {

using drift::core::test::ArenaDriver;
using drift::core::test::run;
using drift::core::test::seedsIn;
using drift::core::test::Settings;

class TestArenaModel : public ::testing::Test {};

// @verifies VER-00586-1
TEST_F(TestArenaModel, RandomOperationsMatchTheReferenceModel) {
  EXPECT_EQ(run<ArenaDriver>(Settings::fromEnv()), "");
  for (const Settings& s : seedsIn(DRIFTCORE_SOURCE_DIR "/tests/integration/drift/core/memory/seeds/arena.txt"))
    EXPECT_EQ(run<ArenaDriver>(s), "") << "kept seed " << s.seed;
}

}  // namespace
