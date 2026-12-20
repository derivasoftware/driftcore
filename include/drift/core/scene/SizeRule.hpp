#ifndef DRIFTCORE_SCENE_SIZERULE_HPP
#define DRIFTCORE_SCENE_SIZERULE_HPP

#include <string>

namespace drift {
namespace core {
namespace scene {

/// A style rule that changes a size, applied before the scene is placed (DS-1334). The selector picks every node
/// ("*"), the node of one identity ("id X") or every node inside it ("in X"). The properties: hide-private (yes or
/// no) on a unit's private rows; layout of a unit (rows, list, table, collapsed) or of a module or package (grid,
/// list, collapsed). A later rule wins over an earlier one on the same node.
struct SizeRule {
  std::string selector;  ///< *, id X or in X
  std::string property;  ///< hide-private or layout
  std::string value;     ///< what the property is set to
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_SIZERULE_HPP
