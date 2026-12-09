#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/workspace/UnreadRoots.hpp"

namespace {

using drift::core::workspace::UnreadRoots;
using drift::core::workspace::Workspace;
using Names = std::vector<std::string>;

/// A name into a root not loaded is no error: refer says it is not loaded and notes the root, once, the first named
/// first; a loaded root is not noted. The workspace is not changed, so one serves several runs (REQ-00964-1).
TEST(TestUnreadRoots, NotesEachRootNamedAndNotLoadedOnceFirstNamedFirst) {
  const Workspace ws({{"compose", "c"}, {"driftspec", "d"}});
  UnreadRoots unread;
  EXPECT_TRUE(unread.refer(ws, "driftspec"));
  EXPECT_FALSE(unread.refer(ws, "intent"));
  EXPECT_FALSE(unread.refer(ws, "driftcore"));
  EXPECT_FALSE(unread.refer(ws, "intent"));
  EXPECT_FALSE(unread.refer(ws, "drfitspec"));  // a misspelt root shows here, and only here
  EXPECT_EQ(unread.names(), (Names{"intent", "driftcore", "drfitspec"}));
  EXPECT_TRUE(unread.refer(ws, ""));  // no prefix: the reader's own root, never noted
  EXPECT_EQ(unread.names(), (Names{"intent", "driftcore", "drfitspec"}));
  UnreadRoots another;
  EXPECT_TRUE(another.names().empty());
  EXPECT_TRUE(another.refer(ws, "compose"));
  EXPECT_TRUE(another.names().empty());
}

}  // namespace
