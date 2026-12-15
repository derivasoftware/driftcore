#include <gtest/gtest.h>

#include "drift/core/kind/Base.hpp"

namespace {

using drift::core::kind::Base;
using drift::core::kind::BaseRelation;

/// The core's bases are the table's first places, in the order Base writes them, entities and relations alike.
TEST(TestId, TheBasesAreTheFirstPlacesInTheirOrder) {
  EXPECT_EQ(drift::core::kind::id(Base::Entity), 0u);
  EXPECT_EQ(drift::core::kind::id(Base::View), 11u);
  EXPECT_EQ(drift::core::kind::id(BaseRelation::Relation), 0u);
  EXPECT_EQ(drift::core::kind::id(BaseRelation::Traces), 3u);
}

}  // namespace
