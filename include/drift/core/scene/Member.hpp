#ifndef DRIFTCORE_SCENE_MEMBER_HPP
#define DRIFTCORE_SCENE_MEMBER_HPP

#include <optional>
#include <string>
#include <vector>

namespace drift {
namespace core {
namespace scene {

/// A row's parts, each as its tool writes it: the core reads none of them, it only composes them into the row's label
/// with the notation of the row's kind (DS-1335). The visibility and the tags are the node's.
struct Member {
  std::string name;
  std::optional<std::vector<std::string>> params;  ///< absent for what is not called; empty for a call without parameters
  std::string type;
  std::string multiplicity;
  std::string defaultValue;
  std::string detail;  ///< what follows the rest as the tool writes it: dd's base relation, ds's command
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_MEMBER_HPP
