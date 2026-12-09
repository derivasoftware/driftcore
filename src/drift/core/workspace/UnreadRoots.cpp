#include "drift/core/workspace/UnreadRoots.hpp"

#include <algorithm>

namespace drift {
namespace core {
namespace workspace {

bool UnreadRoots::refer(const Workspace& workspace, const std::string& name) {
  if (name.empty() || workspace.loaded(name)) return true;  // no prefix: the reader's own root
  if (std::find(names_.begin(), names_.end(), name) == names_.end()) names_.push_back(name);
  return false;
}

}  // namespace workspace
}  // namespace core
}  // namespace drift
