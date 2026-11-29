#include <gtest/gtest.h>

#include "drift/core/format/Format.hpp"

namespace {

/// What a page writer is given besides its document (DS-126): a page titled after nothing, with no reader's
/// stylesheet, framed on nothing, not embedded, a frame 640 pixels high, and no drawing for a walkthrough.
TEST(TestFormatOptions, APageIsWrittenWholeAndPlainUnlessTheOptionsSayOtherwise) {
  const drift::core::format::FormatOptions options{"t"};
  EXPECT_EQ(options.title, "t");
  EXPECT_TRUE(options.css.empty());
  EXPECT_TRUE(options.focus.empty());
  EXPECT_FALSE(options.embed);
  EXPECT_EQ(options.height, 640);
  EXPECT_TRUE(options.drawings.empty());
}

}  // namespace
