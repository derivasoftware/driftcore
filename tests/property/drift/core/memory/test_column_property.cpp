// Column against its std:: model, at random (MEMORY-TEST-CATALOGUE.md §8, P1): seeded, reproducible, shrunk on failure.
#include <gtest/gtest.h>

#include "ColumnDriver.hpp"

namespace {

using drift::core::test::ColumnDriver;
using drift::core::test::run;
using drift::core::test::seedsIn;
using drift::core::test::Settings;

TEST(ColumnProperty, ARandomSequenceReadsAsItsModel) {
  EXPECT_EQ(run<ColumnDriver>(Settings::fromEnv()), "");
}

TEST(ColumnProperty, EveryKeptSeedReadsAsItsModel) {
  for (const Settings& s : seedsIn(DRIFTCORE_SOURCE_DIR "/tests/property/drift/core/memory/seeds/column.txt"))
    EXPECT_EQ(run<ColumnDriver>(s), "") << "seed " << s.seed;
}

}  // namespace
