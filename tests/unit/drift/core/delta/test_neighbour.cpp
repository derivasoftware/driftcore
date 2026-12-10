#include <gtest/gtest.h>

#include "drift/core/delta/Neighbour.hpp"

namespace {

using drift::core::delta::Neighbour;

/// Neighbours order by relation, then direction, then the other entity, and are equal only when all three are
/// (REQ-01473-1): the order the ladder's neighbour lists are kept in.
TEST(TestNeighbour, OrdersByRelationThenDirectionThenTheOther) {
  const Neighbour a{"contains", '<', 7};
  const Neighbour b{"contains", '>', 1};
  const Neighbour c{"uses", '<', 0};
  EXPECT_TRUE(a < b);
  EXPECT_TRUE(b < c);
  EXPECT_FALSE(c < a);
  EXPECT_TRUE((Neighbour{"uses", '<', 1} < Neighbour{"uses", '<', 2}));
  EXPECT_TRUE((a == Neighbour{"contains", '<', 7}));
  EXPECT_FALSE((a == Neighbour{"contains", '<', 8}));
  EXPECT_FALSE(a == b);
}

}  // namespace
