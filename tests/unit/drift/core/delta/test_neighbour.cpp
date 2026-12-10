#include <gtest/gtest.h>

#include "drift/core/delta/Neighbour.hpp"

namespace {

using drift::core::delta::Neighbour;

/// Two neighbours are equal only when relation, direction and the other entity all are (REQ-01473-1): how a side
/// keeps each neighbour once.
TEST(TestNeighbour, IsEqualOnlyInRelationDirectionAndTheOther) {
  const Neighbour a{"contains", '<', 7};
  const Neighbour b{"contains", '>', 7};
  EXPECT_FALSE((a == Neighbour{"uses", '<', 7}));
  EXPECT_TRUE((a == Neighbour{"contains", '<', 7}));
  EXPECT_FALSE((a == Neighbour{"contains", '<', 8}));
  EXPECT_FALSE(a == b);
}

}  // namespace
