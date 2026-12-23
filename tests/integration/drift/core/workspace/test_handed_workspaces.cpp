// @verifies VER-01403-1
#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/workspace/File.hpp"
#include "drift/core/workspace/HandedVersions.hpp"
#include "drift/core/workspace/Root.hpp"
#include "drift/core/workspace/Workspace.hpp"

namespace {

using drift::core::workspace::File;
using drift::core::workspace::HandedVersions;
using drift::core::workspace::Root;
using drift::core::workspace::Workspace;
using Paths = std::vector<std::string>;

/// Two versions of one spec, handed as a walk of git would hand them: no folder behind either.
HandedVersions twoVersions() {
  HandedVersions source;
  source.add("a1", {Root::of("spec", {{"sub/b.ds", "b one\n"}, {"a.ds", "a one\n"}, {"notes.txt", "n\n"}, {".hidden/c.ds", "h\n"}})});
  source.add("b2", {Root::of("spec", {{"a.ds", "a two\n"}, {"sub/b.ds", "b one\n"}, {"sub/new.ds", "new\n"}})});
  return source;
}

/// A version loads from the bytes a caller hands, with no folder on the disk and no shell: its files come in path
/// order as root:relative, hidden ones and other extensions not read, each read back as handed, of its root and
/// displayed as written (REQ-01403-1, REQ-01404-1).
// @verifies VER-01403-1
// @verifies VER-01404-1
TEST(TestHandedWorkspaces, AVersionLoadsFromHandedBytesWithNoFolder) {
  ASSERT_FALSE(std::filesystem::exists("spec"));  // nothing named so on the disk to read by mistake
  const HandedVersions source = twoVersions();
  EXPECT_EQ(source.versions(), (Paths{"a1", "b2"}));

  const Workspace first = source.workspace("a1");
  EXPECT_EQ(first.files(".ds"), (Paths{"spec:a.ds", "spec:sub/b.ds"}));
  EXPECT_EQ(first.files(".txt"), (Paths{"spec:notes.txt"}));
  EXPECT_EQ(first.text("spec:a.ds"), "a one\n");
  EXPECT_EQ(first.rootOf("spec:sub/b.ds"), std::optional<std::size_t>(0));
  EXPECT_EQ(first.display("spec:sub/b.ds"), "spec:sub/b.ds");
  EXPECT_TRUE(first.loaded("spec"));

  const Workspace second = source.workspace("b2");
  EXPECT_EQ(second.files(".ds"), (Paths{"spec:a.ds", "spec:sub/b.ds", "spec:sub/new.ds"}));
  EXPECT_EQ(second.text("spec:a.ds"), "a two\n");
  EXPECT_THROW(second.text("spec:gone.ds"), std::invalid_argument);
}

/// A handed root and a folder are read together under the same rules: the roots in the order given, each file of its
/// own root, a folder's bytes read from the disk (REQ-01403-1).
TEST(TestHandedWorkspaces, AHandedOwnRootReadsBesideAFolder) {
  const std::filesystem::path dir =
      std::filesystem::temp_directory_path() / ("driftcore-handed-" + std::to_string(std::random_device{}()));
  std::filesystem::create_directories(dir / "lib");
  std::ofstream(dir / "lib/x.ds", std::ios::binary) << "x on disk\n";  // these bytes, on Windows too
  const std::string x = (dir / "lib/x.ds").generic_string();

  const Workspace both({Root::of("own", {{"m.ds", "mine\n"}}), {"lib", (dir / "lib").generic_string()}});
  EXPECT_EQ(both.files(".ds"), (Paths{"own:m.ds", x}));
  EXPECT_EQ(both.text("own:m.ds"), "mine\n");
  EXPECT_EQ(both.text(x), "x on disk\n");
  EXPECT_EQ(both.rootOf("own:m.ds"), std::optional<std::size_t>(0));
  EXPECT_EQ(both.rootOf(x), std::optional<std::size_t>(1));
  EXPECT_EQ(both.display(x), "lib:x.ds");
  EXPECT_EQ(both.own().name, "own");
  std::filesystem::remove_all(dir);
}

/// A handed file whose path leaves its root or is not relative is refused, as are two files at one path and a handed
/// root named as another root is (REQ-01403-1).
TEST(TestHandedWorkspaces, RefusesHandedPathsOutsideTheRootTwoOfOnePathAndTwoRootsOfOneName) {
  for (const std::string bad : {"", "/abs.ds", "../up.ds", "a/../b.ds", "./a.ds", "a//b.ds", "a\\b.ds"})
    EXPECT_THROW(Workspace({Root::of("spec", {{bad, "x"}})}), std::invalid_argument) << bad;
  EXPECT_THROW(Workspace({Root::of("spec", {{"a.ds", "1"}, {"a.ds", "2"}})}), std::invalid_argument);
  EXPECT_THROW(Workspace({Root::of("spec", {}), Root::of("spec", {})}), std::invalid_argument);
  EXPECT_THROW(Workspace({Root::of("sp ec", {})}), std::invalid_argument);
  EXPECT_NO_THROW(Workspace({Root::of("a", {}), Root::of("b", {})}));  // two handed roots share no folder
}

/// A version source refuses a version with no name, no root or handed twice, and one asked for and never handed; the
/// versions it keeps load as workspaces in the order handed (REQ-01404-1).
// @verifies VER-01404-1
TEST(TestHandedWorkspaces, AVersionSourceRefusesNoNameNoRootTwiceAndAVersionNeverHanded) {
  HandedVersions source = twoVersions();
  EXPECT_THROW(source.add("", {Root::of("spec", {})}), std::invalid_argument);
  EXPECT_THROW(source.add("c3", {}), std::invalid_argument);
  EXPECT_THROW(source.add("a1", {Root::of("spec", {})}), std::invalid_argument);
  EXPECT_THROW(source.workspace("zz"), std::invalid_argument);
  source.add("c3", {Root::of("spec", {{"only.ds", "c\n"}})});
  EXPECT_EQ(source.versions(), (Paths{"a1", "b2", "c3"}));
  EXPECT_EQ(source.workspace("c3").files(".ds"), (Paths{"spec:only.ds"}));
}

}  // namespace
