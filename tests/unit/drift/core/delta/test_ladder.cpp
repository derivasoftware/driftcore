#include <gtest/gtest.h>

#include <memory>

#include "drift/core/delta/Ladder.hpp"
#include "drift/core/delta/NoHints.hpp"
#include "drift/core/exec/ExecutorFactory.hpp"
#include "drift/core/facts/FactBase.hpp"

namespace {

using drift::core::delta::Ladder;
using drift::core::delta::NoHints;
using drift::core::exec::ExecutorFactory;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::Perspective;

/// Two empty versions make an empty correspondence; one empty side leaves the other's every key unpaired
/// (REQ-01470-1).
TEST(TestLadder, MatchesEmptyVersionsAndLeavesAnAddedVersionUnpaired) {
  const NoHints hints;
  const auto executor = ExecutorFactory::of(4);
  const Ladder ladder(*executor, hints);
  FactBase none;
  none.seal();
  const auto empty = ladder.match(none, none);
  EXPECT_TRUE(empty.pairs().empty());
  EXPECT_TRUE(empty.unpairedBefore().empty());
  FactBase one;
  one.kind("class", Perspective::Static, Containment::Keyed);
  one.entity("A", "class", "");
  one.seal();
  const auto added = ladder.match(none, one);
  EXPECT_TRUE(added.pairs().empty());
  EXPECT_EQ(added.unpairedAfter().size(), 1u);
  EXPECT_EQ(ladder.match(one, one).pairs().size(), 1u);
}

}  // namespace
