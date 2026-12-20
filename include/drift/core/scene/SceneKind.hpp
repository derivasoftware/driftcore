#ifndef DRIFTCORE_SCENE_SCENEKIND_HPP
#define DRIFTCORE_SCENE_SCENEKIND_HPP

#include <string>

#include "drift/core/scene/Role.hpp"

namespace drift {
namespace core {
namespace scene {

/// A word a tool writes as a node's stereotype, declared with its role, its category and how its rows are written
/// (DS-1335). The notation is text with groups in braces, each group one part's name with the text around it,
/// omitted when its part is absent or empty: {vis }{name}({params}){ → type}. Empty, the core's.
struct SceneKind {
  std::string name;
  Role role = Role::Type;
  std::string category;  ///< DS-427's category of the word; "" when none
  std::string notation;  ///< its rows' notation; "" for the core's
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_SCENEKIND_HPP
