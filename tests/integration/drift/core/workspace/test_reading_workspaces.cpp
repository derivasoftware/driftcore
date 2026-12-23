// @verifies VER-00962-1
#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/workspace/Workspace.hpp"

namespace {

using drift::core::workspace::Root;
using drift::core::workspace::Workspace;
using Paths = std::vector<std::string>;

/// Three workspaces written for the test: the reader's own, another beside it, and one inside the own folder.
class TestReadingWorkspaces : public ::testing::Test {
 protected:
  void SetUp() override {
    dir_ = std::filesystem::temp_directory_path() /
           ("driftcore-workspace-" + std::string(::testing::UnitTest::GetInstance()->current_test_info()->name()) + "-" +
            std::to_string(std::random_device{}()));
    write("own/b.ds");
    write("own/a/z.ds");
    write("own/notes.txt");
    write("own/.git/hidden.ds");
    write("own/.draft.ds");
    write("own/inner/c.ds");  // the third root, inside the own folder
    write("other/y.ds");
    write("otherwise/x.ds");  // a folder whose name starts with another root's
  }
  void TearDown() override { std::filesystem::remove_all(dir_); }
  void write(const std::string& name) {
    std::filesystem::create_directories((dir_ / name).parent_path());
    std::ofstream(dir_ / name) << "x\n";
  }
  std::string at(const std::string& name) const { return (dir_ / name).generic_string(); }
  Workspace three() const { return Workspace({{"own", at("own")}, {"other", at("other")}, {"inner", at("own/inner")}}); }

  std::filesystem::path dir_;
};

/// The files of every root, the roots in the order given and each root's files in path order, each file under the
/// deepest root it lies in; hidden files and folders and other extensions are not read (REQ-00962-1).
TEST_F(TestReadingWorkspaces, YieldsEveryRootsFilesRootsInOrderAndPathOrderWithin) {
  EXPECT_EQ(three().files(".ds"), (Paths{at("own/a/z.ds"), at("own/b.ds"), at("other/y.ds"), at("own/inner/c.ds")}));
  EXPECT_EQ(Workspace({{"other", at("other")}, {"own", at("own")}}).files(".ds"),
            (Paths{at("other/y.ds"), at("own/a/z.ds"), at("own/b.ds"), at("own/inner/c.ds")}));
  EXPECT_EQ(three().files(".txt"), (Paths{at("own/notes.txt")}));
}

/// What a symbolic link names is not read: a link could bring one file in twice, or a folder outside every root.
TEST_F(TestReadingWorkspaces, ReadsNoFileThroughASymbolicLink) {
  std::error_code failed;
  std::filesystem::create_symlink(dir_ / "other/y.ds", dir_ / "own/link.ds", failed);
  if (failed) GTEST_SKIP() << "this system makes no symbolic link here: " << failed.message();
  EXPECT_EQ(three().files(".ds"), (Paths{at("own/a/z.ds"), at("own/b.ds"), at("other/y.ds"), at("own/inner/c.ds")}));
}

/// The own root is the first given; a file is of the deepest root its path lies in, compared folder by folder; a path
/// in no root is of none, never the own root (REQ-00962-1).
TEST_F(TestReadingWorkspaces, AFileIsOfTheDeepestRootItLiesInAndAPathOutsideIsOfNone) {
  const Workspace ws = three();
  EXPECT_EQ(ws.own().name, "own");
  EXPECT_EQ(ws.rootOf(at("own/b.ds")), std::optional<std::size_t>(0));
  EXPECT_EQ(ws.rootOf(at("own/inner/c.ds")), std::optional<std::size_t>(2));
  EXPECT_EQ(ws.rootOf(at("other/y.ds")), std::optional<std::size_t>(1));
  EXPECT_EQ(ws.rootOf(at("otherwise/x.ds")), std::nullopt);  // otherwise is not inside other
  EXPECT_EQ(ws.rootOf(at("own/a/../b.ds")), std::optional<std::size_t>(0));  // normalised first
}

/// A path for a person to read names its root and the path inside it; one in no root is left as it is (REQ-00962-1).
TEST_F(TestReadingWorkspaces, DisplaysAPathAsItsRootAndThePathInsideIt) {
  const Workspace ws = three();
  EXPECT_EQ(ws.display(at("own/a/z.ds")), "own:a/z.ds");
  EXPECT_EQ(ws.display(at("own/inner/c.ds")), "inner:c.ds");
  EXPECT_EQ(ws.display(at("otherwise/x.ds")), at("otherwise/x.ds"));
}

/// Two roots of one name are refused, naming both folders: name:thing would mean either. So are none, a root no
/// written name reaches, and two roots of one folder (REQ-00962-1).
TEST_F(TestReadingWorkspaces, RefusesTwoRootsOfOneNameOrFolderNoneAndANameNoneReaches) {
  try {
    Workspace({{"own", at("own")}, {"own", at("other")}});
    FAIL() << "two roots named own were taken";
  } catch (const std::invalid_argument& e) {
    EXPECT_NE(std::string(e.what()).find(at("own")), std::string::npos);
    EXPECT_NE(std::string(e.what()).find(at("other")), std::string::npos);
  }
  EXPECT_THROW(Workspace(std::vector<Root>{}), std::invalid_argument);
  EXPECT_THROW(Workspace({{"", at("own")}}), std::invalid_argument);
  EXPECT_THROW(Workspace({{"my spec", at("own")}}), std::invalid_argument);  // no written name reaches it
  EXPECT_THROW(Workspace({{"own", at("own")}, {"again", at("own/a/..")}}), std::invalid_argument);  // one folder
  EXPECT_TRUE(three().loaded("other"));
  EXPECT_FALSE(three().loaded("driftproc"));
}

/// A root whose folder cannot be walked is said, not read as empty.
TEST_F(TestReadingWorkspaces, ARootWhoseFolderCannotBeWalkedThrows) {
  EXPECT_THROW(Workspace({{"gone", at("gone")}}).files(".ds"), std::filesystem::filesystem_error);
}

}  // namespace
