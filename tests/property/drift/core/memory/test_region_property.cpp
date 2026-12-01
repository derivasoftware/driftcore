// Region against its std:: model, at random (MEMORY-TEST-CATALOGUE.md §8, P1): seeded, reproducible, shrunk on failure.
#include <gtest/gtest.h>

#include "RegionDriver.hpp"

namespace {

using drift::core::test::RegionDriver;
using drift::core::test::run;
using drift::core::test::seedsIn;
using drift::core::test::Settings;

TEST(RegionProperty, ARandomSequenceReadsAsItsModel) {
  EXPECT_EQ(run<RegionDriver>(Settings::fromEnv()), "");
}

TEST(RegionProperty, EveryKeptSeedReadsAsItsModel) {
  for (const Settings& s : seedsIn(DRIFTCORE_SOURCE_DIR "/tests/property/drift/core/memory/seeds/region.txt"))
    EXPECT_EQ(run<RegionDriver>(s), "") << "seed " << s.seed;
}

}  // namespace
