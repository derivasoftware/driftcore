#include <gtest/gtest.h>

#include "drift/core/layout/Band.hpp"

namespace {

/// A band is a gap under a layer (DS-392).
TEST(TestBand, ItIsEmptyUntilItIsTold) {
  const drift::core::layout::Band v;
  EXPECT_EQ(v.top + v.bottom, 0);
}

}  // namespace
