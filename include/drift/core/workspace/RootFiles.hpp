#ifndef DRIFTCORE_WORKSPACE_ROOTFILES_HPP
#define DRIFTCORE_WORKSPACE_ROOTFILES_HPP

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace drift {
namespace core {
namespace workspace {

/// One root's files, however they are held (DS-1038): a folder on the disk (FolderFiles) or the files a caller hands
/// (HandedFiles). A Workspace holds one per root and keeps the rules across roots (names, order, the deepest root) for
/// itself; each shape answers for its own files only.
class RootFiles {
 public:
  virtual ~RootFiles() = default;
  /// The folder it reads, absolute and normal; none for handed files.
  virtual std::optional<std::filesystem::path> folder() const = 0;
  /// Its files of `extension` (with its dot), hidden ones not read, in the byte order of their paths, each as a path
  /// the workspace yields.
  virtual std::vector<std::string> files(const std::string& extension) const = 0;
  /// How deep `path` lies in it, in folder parts; none when it does not. A handed root claims its `name:` paths above
  /// any folder.
  virtual std::optional<std::size_t> depth(const std::string& path) const = 0;
  /// The part of `path`, which lies in it, inside it: generic, relative.
  virtual std::string relative(const std::string& path) const = 0;
  /// The bytes of `path`, which lies in it.
  virtual std::string text(const std::string& path) const = 0;
};

}  // namespace workspace
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_WORKSPACE_ROOTFILES_HPP
