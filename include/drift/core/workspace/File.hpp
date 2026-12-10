#ifndef DRIFTCORE_WORKSPACE_FILE_HPP
#define DRIFTCORE_WORKSPACE_FILE_HPP

#include <string>

namespace drift {
namespace core {
namespace workspace {

/// One file a caller hands a workspace, with no folder behind it (DS-1038): its path inside its root, relative and in
/// generic form (`sub/a.ds`), and its bytes as read, from git or from a save.
struct File {
  std::string path;
  std::string bytes;
};

}  // namespace workspace
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_WORKSPACE_FILE_HPP
