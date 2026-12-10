#include <gtest/gtest.h>

#include <filesystem>
#include <iterator>
#include <fstream>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/workspace/FolderFiles.hpp"

namespace {

using drift::core::workspace::FolderFiles;
using Paths = std::vector<std::string>;

/// A folder written for the test, removed after it.
class TestFolderFiles : public ::testing::Test {
 protected:
  void SetUp() override {
    dir_ = std::filesystem::temp_directory_path() / ("driftcore-folder-files-" + std::to_string(std::random_device{}()));
    for (const char* name : {"b.ds", "a/z.ds", ".git/h.ds", "n.txt"}) {
      std::filesystem::create_directories((dir_ / name).parent_path());
      std::ofstream(dir_ / name) << name;
    }
  }
  void TearDown() override { std::filesystem::remove_all(dir_); }
  std::string at(const std::string& name) const { return (dir_ / name).generic_string(); }
  std::filesystem::path dir_;
};

/// A folder's files of an extension in path order, hidden ones skipped, each read from the disk; a file that is not
/// there cannot be read (REQ-00962-1, REQ-01403-1).
TEST_F(TestFolderFiles, WalksItsFilesInPathOrderAndReadsThemFromTheDisk) {
  const FolderFiles folder(dir_.generic_string());
  EXPECT_EQ(folder.files(".ds"), (Paths{at("a/z.ds"), at("b.ds")}));
  EXPECT_EQ(folder.text(at("a/z.ds")), "a/z.ds");
  EXPECT_THROW(folder.text(at("gone.ds")), std::runtime_error);
  EXPECT_EQ(folder.folder(), std::optional<std::filesystem::path>(FolderFiles::normal(dir_.generic_string())));
}

/// A path lies in the folder as deep as the folder's parts, compared part by part, and its part inside is relative
/// (REQ-00962-1).
TEST_F(TestFolderFiles, APathLiesInItPartByPart) {
  const FolderFiles folder(dir_.generic_string() + "/");
  const std::filesystem::path normal = FolderFiles::normal(dir_.generic_string());
  const auto parts = static_cast<std::size_t>(std::distance(normal.begin(), normal.end()));
  EXPECT_EQ(folder.depth(at("a/z.ds")), std::optional<std::size_t>(parts));
  EXPECT_FALSE(folder.depth(dir_.generic_string() + "x/a.ds").has_value());  // a sibling whose name starts with it
  EXPECT_EQ(folder.relative(at("a/z.ds")), "a/z.ds");
}

}  // namespace
