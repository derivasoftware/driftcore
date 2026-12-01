// LimitExceeded: what a limit of the memory module throws.
#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "drift/core/memory/LimitExceeded.hpp"

using drift::core::memory::LimitExceeded;

TEST(TestLimitExceeded, ItNamesTheTypeTheLimitAndTheRequestAndIsALengthError) {
  const LimitExceeded limit("Column", 100, 101);
  EXPECT_EQ(limit.type(), "Column");
  EXPECT_EQ(limit.limit(), 100u);
  EXPECT_EQ(limit.requested(), 101u);
  const std::string what = limit.what();
  EXPECT_NE(what.find("Column"), std::string::npos);
  EXPECT_NE(what.find("100"), std::string::npos);
  EXPECT_NE(what.find("101"), std::string::npos);
  try {
    throw LimitExceeded("Region", 1, 2);
  } catch (const std::length_error& asStandard) {
    EXPECT_NE(std::string(asStandard.what()).find("Region"), std::string::npos);
  }
}
