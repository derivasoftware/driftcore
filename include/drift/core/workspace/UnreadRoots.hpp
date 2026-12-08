#ifndef DRIFTCORE_WORKSPACE_UNREADROOTS_HPP
#define DRIFTCORE_WORKSPACE_UNREADROOTS_HPP

#include <string>
#include <vector>

#include "drift/core/workspace/Workspace.hpp"

namespace drift {
namespace core {
namespace workspace {

/// The roots a run names and did not load (DS-1006, DS-947), owned by the tool's run. A name into a root not loaded is
/// an external dependency, never an error; its root is listed once, the first named first, and the tool writes that
/// list in its output, where a misspelt root shows.
class UnreadRoots {
 public:
  /// Whether the root `name` is loaded in `workspace`; one that is not is noted, once. Never throws for a name it
  /// does not know. An empty name, what split() gives a name with no prefix, is the reader's own root: loaded, and
  /// never noted.
  bool refer(const Workspace& workspace, const std::string& name);
  /// The roots noted, the first named first, each once.
  const std::vector<std::string>& names() const { return names_; }

 private:
  std::vector<std::string> names_;
};

}  // namespace workspace
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_WORKSPACE_UNREADROOTS_HPP
