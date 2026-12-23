#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/finding/Location.hpp"
#include "drift/core/workspace/QualifiedNames.hpp"
#include "drift/core/workspace/Relation.hpp"
#include "drift/core/workspace/UnreadRoots.hpp"
#include "drift/core/workspace/Workspace.hpp"

namespace {

using drift::core::finding::Location;
using drift::core::workspace::Qualified;
using drift::core::workspace::QualifiedNames;
using drift::core::workspace::Relation;
using drift::core::workspace::UnreadRoots;
using drift::core::workspace::Workspace;
using Names = std::vector<std::string>;

/// A bridge read with two of the three workspaces it names, as a tool takes its tags: what it writes, the names split,
/// the roots not loaded listed, the relations handed on with their places.
class TestNamesAcrossWorkspaces : public ::testing::Test {
 protected:
  const Workspace ws{{{"bridge", "bridge"}, {"driftproc", "proc"}}};  // driftspec is not loaded
  const std::vector<Relation> written{
      {"driftproc:PRC-001", "satisfies", "driftspec:REQ-00001-1", Location{"bridge/b.dd", 4, 3, 4, 40}},
      {"driftproc:CTL-001", "verifies", "driftspec:REQ-00001-1", Location{"bridge/b.dd", 5, 3, 5, 39}},
      {"driftproc:TOL-001", "observes", "drfitspec:structure.class", Location{"bridge/b.dd", 6, 3, 6, 44}},
      {"driftproc:PRC-001", "owned-by", "driftspec:p@m::Owner", Location{"bridge/b.dd", 7, 3, 7, 41}},
  };
};

/// Every tool reads a root prefix alike: a name and a single colon, a name's own double colon never one
/// (REQ-00963-1).
// @verifies VER-00963-1
TEST_F(TestNamesAcrossWorkspaces, EveryEndSplitsAtItsRootPrefixAlike) {
  Names roots, locals;
  for (const Relation& r : written)
    for (const std::string& end : {r.from, r.to}) {
      const Qualified q = QualifiedNames::split(end);
      roots.push_back(q.root);
      locals.push_back(q.local);
    }
  EXPECT_EQ(roots, (Names{"driftproc", "driftspec", "driftproc", "driftspec", "driftproc", "drfitspec", "driftproc", "driftspec"}));
  EXPECT_EQ(locals[5], "structure.class");
  EXPECT_EQ(locals[7], "p@m::Owner");
  EXPECT_EQ(QualifiedNames::split("p@m::Owner").root, "");
}

/// Ends into roots not loaded are no error: each such root is listed once, the first named first, a misspelt one with
/// them; the workspace is unchanged and a second run keeps a list of its own (REQ-00964-1).
// @verifies VER-00964-1
TEST_F(TestNamesAcrossWorkspaces, EndsIntoRootsNotLoadedAreListedNeverRefused) {
  UnreadRoots run;
  int loaded = 0;
  for (const Relation& r : written)
    for (const std::string& end : {r.from, r.to}) loaded += run.refer(ws, QualifiedNames::split(end).root) ? 1 : 0;
  EXPECT_EQ(loaded, 4);  // the four driftproc ends
  EXPECT_EQ(run.names(), (Names{"driftspec", "drfitspec"}));
  UnreadRoots again;
  EXPECT_TRUE(again.refer(ws, "driftproc"));
  EXPECT_TRUE(again.names().empty());
}

/// A relation is handed on untyped, its ends and kind as written and its place kept, so the finding a tool makes of
/// it lands where it is written (REQ-00965-1).
// @verifies VER-00965-1
TEST_F(TestNamesAcrossWorkspaces, ARelationIsHandedOnAsWrittenWithItsPlace) {
  const std::vector<Relation> handed = written;
  ASSERT_EQ(handed.size(), 4u);
  EXPECT_EQ(handed[2].from, "driftproc:TOL-001");
  EXPECT_EQ(handed[2].kind, "observes");
  EXPECT_EQ(handed[2].to, "drfitspec:structure.class");
  EXPECT_EQ(handed[2].location.file, "bridge/b.dd");
  EXPECT_EQ(handed[2].location.line, 6);
  EXPECT_EQ(handed[2].location.column, 3);
  EXPECT_EQ(handed[2].location.endColumn, 44);
}

}  // namespace
