#ifndef DRIFTCORE_SCENE_NODE_HPP
#define DRIFTCORE_SCENE_NODE_HPP

#include <optional>
#include <string>
#include <vector>

#include "drift/core/scene/Measures.hpp"
#include "drift/core/scene/Member.hpp"
#include "drift/core/scene/Role.hpp"
#include "drift/core/scene/Tag.hpp"

namespace drift {
namespace core {
namespace scene {

/// One thing drawn in the scene: a package, a module, an interface, a unit (class,
/// function, enum) or a row (a member, an operation, a function's signature). It carries its measures, never a box:
/// the core places every node (DS-1348).
struct Node {
  std::string id;          ///< the model identity; a function's signature row is the function's id + "#sig"
  std::string kind;        ///< package, module, interface, unit or row
  std::string parent;      ///< the node it is drawn inside; empty at the top
  std::string label;       ///< what is written in it
  std::string stereotype;  ///< the model kind it stands for: class, dataclass, function, enum, method, attribute, operation...
  std::string visibility;  ///< + or -
  std::vector<std::string> requirements;  ///< the requirements and constraints it is linked to
  std::string language;  ///< the language its entity is written in, as the tool derives it; "" when it has none (DS-1264)
  Measures measures;     ///< what it asks of its box: the core places it from them, the tool gives no box (DS-1334, DS-1348)
  std::optional<Role> role;     ///< its own role, when its model gives one; else its kind's (DS-1335)
  std::vector<Tag> tags;        ///< the tags its model gives it, in the tool's order (DS-1335)
  std::optional<Member> member;  ///< a row's parts, from which the core composes its label (DS-1335)
  std::string from;              ///< a row's: the box it is inherited from, a base or a trait; empty when its own (DS-1377)
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_NODE_HPP
