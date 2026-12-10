#ifndef DRIFTCORE_WORKSPACE_VERSIONSOURCE_HPP
#define DRIFTCORE_WORKSPACE_VERSIONSOURCE_HPP

#include <string>
#include <vector>

#include "drift/core/workspace/Root.hpp"
#include "drift/core/workspace/Workspace.hpp"

namespace drift {
namespace core {
namespace workspace {

/// Where a tool's versions come from (DS-1038): git revisions, the saves of a live session, a release. Each version is
/// a name and the roots it is read from, handed or a folder; the core reads no git and runs no shell (Owner, decision
/// 4, 2026-12-11): a caller that walks git hands each version's files.
class VersionSource {
 public:
  virtual ~VersionSource() = default;
  /// The versions, oldest first, each name once.
  virtual std::vector<std::string> versions() const = 0;
  /// A version's roots, the first the reader's own. Throw std::invalid_argument: a version this source has not.
  virtual std::vector<Root> roots(const std::string& version) const = 0;
  /// A version as a Workspace, by the workspace's own rules.
  Workspace workspace(const std::string& version) const { return Workspace(roots(version)); }
};

}  // namespace workspace
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_WORKSPACE_VERSIONSOURCE_HPP
