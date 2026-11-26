#include <gtest/gtest.h>

#include "ds/finding/SeverityId.hpp"

namespace {

using ds::finding::SeverityId;

/// A severity is its place in a table, compared by that place; a language names its own as constants.
TEST(TestSeverityId, ASeverityIsItsPlaceInATable) {
  constexpr SeverityId note{2};
  static_assert(note.index() == 2, "a severity id is usable as a constant");
  EXPECT_EQ(note, SeverityId{2});
  EXPECT_NE(note, SeverityId{0});
  EXPECT_EQ(SeverityId{0}.index(), 0U);
}

}  // namespace
