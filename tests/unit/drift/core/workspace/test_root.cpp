#include <gtest/gtest.h>

#include "drift/core/workspace/Root.hpp"

namespace {

using drift::core::workspace::Root;

/// A root made of the files given is handed, with no folder, and keeps the files as given (REQ-01403-1).
TEST(TestRoot, ARootOfTheFilesGivenIsHandedWithNoFolder) {
  const Root handed = Root::of("spec", {{"a.ds", "bytes"}});
  EXPECT_TRUE(handed.handed);
  EXPECT_EQ(handed.name, "spec");
  EXPECT_EQ(handed.folder, "");
  ASSERT_EQ(handed.files.size(), 1u);
  EXPECT_EQ(handed.files.front().path, "a.ds");
  EXPECT_EQ(handed.files.front().bytes, "bytes");
  const Root folder{"lib", "/x/lib"};
  EXPECT_FALSE(folder.handed);
  EXPECT_TRUE(folder.files.empty());
}

}  // namespace
