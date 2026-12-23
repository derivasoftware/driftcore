// Column against its std:: reference model, at random (the Column's property requirement; MEMORY-TEST-CATALOGUE.md section 8): seeded and
// reproducible (DRIFT_PROPERTY_SEED, DRIFT_PROPERTY_STEPS for the nightly millions), a failure shrunk and printed with
// its seed, every seed once found failing kept in seeds/column.txt. The same driver is the fuzz target fuzz_column.
#include <gtest/gtest.h>

#include "../../../../support/memory/ColumnDriver.hpp"

namespace {

using drift::core::test::ColumnDriver;
using drift::core::test::run;
using drift::core::test::seedsIn;
using drift::core::test::Settings;

class TestColumnModel : public ::testing::Test {};

// @verifies VER-00598-1
TEST_F(TestColumnModel, RandomOperationsMatchAStdVector) {
  EXPECT_EQ(run<ColumnDriver>(Settings::fromEnv()), "");
  for (const Settings& s : seedsIn(DRIFTCORE_SOURCE_DIR "/tests/integration/drift/core/memory/seeds/column.txt"))
    EXPECT_EQ(run<ColumnDriver>(s), "") << "kept seed " << s.seed;
}

}  // namespace
