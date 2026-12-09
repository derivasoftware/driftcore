#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/workspace/Workspace.hpp"

namespace {

using drift::core::workspace::Root;
using drift::core::workspace::Workspace;

/// The roots as given, the first the own one; which names are loaded; a clash, none, or a root with no name refused.
TEST(TestWorkspace, KeepsTheRootsAsGivenTheFirstItsOwn) {
  const Workspace ws({{"compose", "c"}, {"driftspec", "d"}});
  ASSERT_EQ(ws.roots().size(), 2u);
  EXPECT_EQ(ws.own().name, "compose");
  EXPECT_EQ(ws.roots()[1].folder, "d");
  EXPECT_TRUE(ws.loaded("driftspec"));
  EXPECT_FALSE(ws.loaded("intent"));
  EXPECT_THROW(Workspace({{"a", "x"}, {"a", "y"}}), std::invalid_argument);
  EXPECT_THROW(Workspace(std::vector<Root>{}), std::invalid_argument);
  EXPECT_THROW(Workspace({{"", "x"}}), std::invalid_argument);
}

/// A root no written name could reach is refused by split()'s own rule; so are two roots of one folder, however it is
/// written.
TEST(TestWorkspace, RefusesARootNoNameReachesAndTwoRootsOfOneFolder) {
  EXPECT_THROW(Workspace({{"a b", "x"}}), std::invalid_argument);
  EXPECT_THROW(Workspace({{"pkg@m", "x"}}), std::invalid_argument);
  EXPECT_THROW(Workspace({{"a:b", "x"}}), std::invalid_argument);
  EXPECT_THROW(Workspace({{"one", "x"}, {"two", "x/"}}), std::invalid_argument);
  EXPECT_THROW(Workspace({{"one", "x"}, {"two", "y/../x"}}), std::invalid_argument);
  EXPECT_NO_THROW(Workspace({{"one", "x"}, {"two", "x/inner"}}));  // a root inside another is two folders
}

/// A folder however it is written, with a trailing separator or through `..`, is one normal folder: the form two roots
/// are told apart by, which a tool dedupes its folders with (DS-1012).
TEST(TestWorkspace, OneFolderHoweverWrittenIsOneNormalFolder) {
  EXPECT_EQ(Workspace::normalFolder("x"), Workspace::normalFolder("x/"));
  EXPECT_EQ(Workspace::normalFolder("x"), Workspace::normalFolder("y/../x"));
  EXPECT_EQ(Workspace::normalFolder("x"), Workspace::normalFolder("./x"));
  EXPECT_NE(Workspace::normalFolder("x"), Workspace::normalFolder("x/inner"));
  EXPECT_TRUE(Workspace::normalFolder("x").is_absolute());
  EXPECT_EQ(Workspace::normalFolder("x").filename(), "x");
}

}  // namespace
