#ifndef DRIFTCORE_WORKSPACE_ROOT_HPP
#define DRIFTCORE_WORKSPACE_ROOT_HPP

#include <string>

namespace drift {
namespace core {
namespace workspace {

/// One workspace a tool reads (DS-1006): the name its things are written under from outside (`name:`) and the folder
/// its files are in.
struct Root {
  std::string name;
  std::string folder;
};

}  // namespace workspace
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_WORKSPACE_ROOT_HPP
