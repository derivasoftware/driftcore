#ifndef DRIFTCORE_WORKSPACE_HANDEDFILES_HPP
#define DRIFTCORE_WORKSPACE_HANDEDFILES_HPP

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "drift/core/workspace/File.hpp"
#include "drift/core/workspace/RootFiles.hpp"

namespace drift {
namespace core {
namespace workspace {

/// A root's files as a caller hands them (DS-1038), held in memory and never read from the disk: yielded as
/// `name:relative`, kept sorted by path so a read is a binary search.
class HandedFiles : public RootFiles {
 public:
  /// The root's name and its files, taken (moved, not copied). Throw std::invalid_argument: a path that is not relative
  /// and inside the root (empty, absolute, not generic, or with an empty, `.` or `..` part), or two files at one path.
  HandedFiles(std::string name, std::vector<File> files);
  std::optional<std::filesystem::path> folder() const override { return std::nullopt; }
  std::vector<std::string> files(const std::string& extension) const override;
  /// Above every folder for a path written `name:`; none for any other.
  std::optional<std::size_t> depth(const std::string& path) const override;
  std::string relative(const std::string& path) const override;
  /// Throw std::invalid_argument: no file at that path was handed.
  std::string text(const std::string& path) const override;

 private:
  /// Refuse a path that is not relative and inside the root.
  static void checkPath(const std::string& root, const std::string& path);
  /// Whether one of a path's parts starts with a dot, as a folder walk skips .git and .venv.
  static bool hidden(const std::string& path);

  std::string name_;
  std::vector<File> files_;  // sorted by path
};

}  // namespace workspace
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_WORKSPACE_HANDEDFILES_HPP
