#include <gtest/gtest.h>

#include "drift/core/finding/CodeId.hpp"

namespace {

using drift::core::finding::CodeId;

/// A code that is data is its place in its catalogue's rows, compared by that place, as a severity is (DS-598).
TEST(TestCodeId, ACodeThatIsDataIsItsPlaceInItsRows) {
  constexpr CodeId first{0};
  static_assert(first.index() == 0, "a code id is usable as a constant");
  EXPECT_EQ(CodeId{3}, CodeId{3});
  EXPECT_NE(CodeId{3}, first);
  EXPECT_EQ(CodeId{7}.index(), 7U);
}

}  // namespace
