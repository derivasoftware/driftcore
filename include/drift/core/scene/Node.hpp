#ifndef DRIFTCORE_SCENE_NODE_HPP
#define DRIFTCORE_SCENE_NODE_HPP

#include <string>
#include <vector>

#include "drift/core/layout/Box.hpp"
#include "drift/core/scene/Measures.hpp"

namespace drift {
namespace core {
namespace scene {

/// One thing drawn in the scene: a package, a module, an interface, a unit (class,
/// function, enum) or a row (a member, an operation, a function's signature).
struct Node {
  std::string id;          ///< the model identity; a function's signature row is the function's id + "#sig"
  std::string kind;        ///< package, module, interface, unit or row
  std::string parent;      ///< the node it is drawn inside; empty at the top
  std::string label;       ///< what is written in it
  std::string stereotype;  ///< the model kind it stands for: class, dataclass, function, enum, method, attribute, operation...
  std::string visibility;  ///< + or -
  std::vector<std::string> requirements;  ///< the requirements and constraints it is linked to
  drift::core::layout::Box full;          ///< its place with every member drawn
  bool lean = false;                      ///< whether it keeps a place when private members are hidden
  drift::core::layout::Box leanBox;       ///< its place with private members hidden
  std::string language;  ///< the language its entity is written in, as the tool derives it; "" when it has none (DS-1264)
  Measures measures;     ///< what it asks of its box, read when the scene carries a placement (DS-1334)
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_NODE_HPP
