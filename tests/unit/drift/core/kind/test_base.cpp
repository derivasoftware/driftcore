#include <gtest/gtest.h>

#include "drift/core/kind/Base.hpp"

namespace {

using drift::core::kind::Base;

/// A base is its bare name, its parent ("" for a root) and the fields every kind under it declares.
TEST(TestBase, ABaseKeepsItsNameParentAndFields) {
  const Base view{"view", "", {"include", "exclude", "depth"}};
  EXPECT_EQ(view.name, "view");
  EXPECT_TRUE(view.parent.empty());
  EXPECT_EQ(view.fields.size(), 3u);
}

}  // namespace
