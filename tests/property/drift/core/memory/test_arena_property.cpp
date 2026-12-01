// Arena against its std:: model, at random (MEMORY-TEST-CATALOGUE.md §8, P1): seeded, reproducible, shrunk on failure.
#include <gtest/gtest.h>

#include "ArenaDriver.hpp"

namespace {

using drift::core::test::ArenaDriver;
using drift::core::test::run;
using drift::core::test::seedsIn;
using drift::core::test::Settings;

TEST(ArenaProperty, ARandomSequenceReadsAsItsModel) {
  EXPECT_EQ(run<ArenaDriver>(Settings::fromEnv()), "");
}

TEST(ArenaProperty, EveryKeptSeedReadsAsItsModel) {
  for (const Settings& s : seedsIn(DRIFTCORE_SOURCE_DIR "/tests/property/drift/core/memory/seeds/arena.txt"))
    EXPECT_EQ(run<ArenaDriver>(s), "") << "seed " << s.seed;
}

}  // namespace
