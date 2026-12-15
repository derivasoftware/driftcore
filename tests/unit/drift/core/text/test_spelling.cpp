#include <gtest/gtest.h>

#include "drift/core/text/Spelling.hpp"

namespace {

using drift::core::text::Spelling;

/// One edit apart: a letter changed, added or dropped, or two neighbours swapped (DS-1201 T4-1).
class TestSpelling : public ::testing::Test {};

TEST_F(TestSpelling, OneLetterOrOneSwapIsOneEditApart) {
  EXPECT_TRUE(Spelling::oneEditApart("status", "statsu"));   // neighbours swapped
  EXPECT_TRUE(Spelling::oneEditApart("status", "statis"));   // one changed
  EXPECT_TRUE(Spelling::oneEditApart("status", "statuss"));  // one added
  EXPECT_TRUE(Spelling::oneEditApart("status", "statu"));    // one dropped
  EXPECT_FALSE(Spelling::oneEditApart("status", "status"));  // not apart from itself
  EXPECT_FALSE(Spelling::oneEditApart("status", "sutats"));
  EXPECT_FALSE(Spelling::oneEditApart("status", "stat"));
  EXPECT_FALSE(Spelling::oneEditApart("ab", "ba x"));
}

}  // namespace
