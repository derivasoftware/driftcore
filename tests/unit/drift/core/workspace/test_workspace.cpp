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

}  // namespace
