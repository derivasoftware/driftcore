#ifndef DRIFTCORE_WORKSPACE_WORKSPACE_HPP
#define DRIFTCORE_WORKSPACE_WORKSPACE_HPP

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "drift/core/workspace/Root.hpp"

namespace drift {
namespace core {
namespace workspace {

/// The workspaces a tool reads together (DS-1006): roots in the order given, the first the reader's own. It yields
/// their files and answers which root a file is of; it parses nothing (a tool reads its files its own way) and
/// resolves no scope (outer scopes, packages and ids stay the tool's). It never changes once made, so a tool holds one
/// across several passes; the roots a run names and did not load are noted apart (UnreadRoots).
class Workspace {
 public:
  /// The roots, the first the reader's own. Throw std::invalid_argument: none; a root whose name no written name can
  /// reach (QualifiedNames::isRootName: empty, or holding a space, `@` or a colon); two roots of one name, or of one
  /// folder (its absolute normal form, std::filesystem::weakly_canonical), naming both. The folders are made absolute
  /// and normal here, once.
  explicit Workspace(std::vector<Root> roots);

  /// A folder in the form roots are compared in: absolute and normal (std::filesystem::weakly_canonical), `x/` the
  /// folder x. Two spellings of one folder give one path, so a tool that dedupes the folders it is given before making
  /// a Workspace does it by the workspace's own rule (DS-1012).
  static std::filesystem::path normalFolder(const std::string& folder);
  const std::vector<Root>& roots() const { return roots_; }
  /// The reader's own root: the first given.
  const Root& own() const { return roots_.front(); }
  /// The place in roots() of the root whose folder `path` lies in, the deepest when several do; none when it lies in
  /// no root, which a caller must not take for the own root. Both are made absolute and normal
  /// (std::filesystem::weakly_canonical) and compared folder by folder, so /x/foobar is not inside /x/foo.
  std::optional<std::size_t> rootOf(const std::string& path) const;
  /// Every regular file under the roots whose extension is `extension` (with its dot, ".ds"): the roots in the order
  /// given, each root's files in the byte order of their paths' generic strings, each file once, under the deepest
  /// root it lies in. Skipped: what a symbolic link names, and every file or folder whose name starts with a dot
  /// (.git, .venv). A build folder inside a root is read like any other: a tool leaves it out by its roots. A folder
  /// it cannot walk throws std::filesystem::filesystem_error.
  std::vector<std::string> files(const std::string& extension) const;
  /// Whether a root of that name was loaded.
  bool loaded(const std::string& name) const;
  /// `path` for a message, `root:relative` (the relative part in generic form); the path as given when it lies in no
  /// root. A finding's Location keeps the path as read: this is for the text a person reads.
  std::string display(const std::string& path) const;

 private:
  std::vector<Root> roots_;
  std::vector<std::filesystem::path> folders_;  // each root's folder, absolute and normal, made once
};

}  // namespace workspace
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_WORKSPACE_WORKSPACE_HPP
