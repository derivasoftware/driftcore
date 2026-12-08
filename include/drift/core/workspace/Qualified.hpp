#ifndef DRIFTCORE_WORKSPACE_QUALIFIED_HPP
#define DRIFTCORE_WORKSPACE_QUALIFIED_HPP

#include <string>

namespace drift {
namespace core {
namespace workspace {

/// A written name split at its root prefix (DS-1006): the root it names, empty when it names none, and the name inside
/// that root, as written.
struct Qualified {
  std::string root;
  std::string local;
};

}  // namespace workspace
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_WORKSPACE_QUALIFIED_HPP
