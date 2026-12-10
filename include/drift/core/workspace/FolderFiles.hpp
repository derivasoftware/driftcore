#ifndef DRIFTCORE_WORKSPACE_FOLDERFILES_HPP
#define DRIFTCORE_WORKSPACE_FOLDERFILES_HPP

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "drift/core/workspace/RootFiles.hpp"

namespace drift {
namespace core {
namespace workspace {

/// A root's files in a folder on the disk (DS-1006): walked, hidden files and folders and symbolic links skipped, a
/// file's bytes read from the disk.
class FolderFiles : public RootFiles {
 public:
  /// The folder as given, walked as given; its absolute normal form made once, to compare by.
  explicit FolderFiles(std::string folder);
  /// A folder in the form roots are compared in: absolute and normal (std::filesystem::weakly_canonical), `x/` the
  /// folder x.
  static std::filesystem::path normal(const std::string& folder);
  std::optional<std::filesystem::path> folder() const override { return normal_; }
  /// Throw std::filesystem::filesystem_error: a folder it cannot walk.
  std::vector<std::string> files(const std::string& extension) const override;
  /// Compared folder by folder, both absolute and normal, so /x/foobar is not inside /x/foo.
  std::optional<std::size_t> depth(const std::string& path) const override;
  std::string relative(const std::string& path) const override;
  /// Throw std::runtime_error: a file it cannot read.
  std::string text(const std::string& path) const override;

 private:
  std::string given_;
  std::filesystem::path normal_;
};

}  // namespace workspace
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_WORKSPACE_FOLDERFILES_HPP
