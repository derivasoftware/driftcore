#ifndef DRIFTCORE_SCENE_PLACEMENTPROFILE_HPP
#define DRIFTCORE_SCENE_PLACEMENTPROFILE_HPP

#include <string>
#include <vector>

#include "drift/core/scene/ContainerMeasures.hpp"
#include "drift/core/scene/LeafMeasures.hpp"

namespace drift {
namespace core {
namespace scene {

/// How a tool measures and arranges its scene, for the core to place it (DS-1334): the measures of each kind of box
/// and which of the core's arranging rules it switches on. Every rule depends on sizes and identities only; the
/// order of a box's children is the order the tool gives them.
struct PlacementProfile {
  LeafMeasures unit;                             ///< a unit's measures
  LeafMeasures iface;                            ///< an interface's measures
  ContainerMeasures root;                        ///< the top, which holds the boxes with no parent
  ContainerMeasures package;                     ///< a package's measures
  ContainerMeasures module;                      ///< a module's measures
  ContainerMeasures room;                        ///< the room kept above a nested module, for its name
  double treeDrop = 44;                          ///< between a base and the row of what inherits from it
  double treeGap = 22;                           ///< between the boxes of that row
  std::vector<std::string> inherits{"inherits"}; ///< the link kinds that count as inheritance
  bool sortByHeight = true;                      ///< a container's units by height, tallest first
  bool trees = true;                             ///< a base and what inherits from it in one container are one block, base above
  bool treesFirst = true;                        ///< those blocks come first
  bool ports = true;                             ///< a package's interfaces sit on its left border
  bool ifacesFirst = true;                       ///< a module's own interfaces come first
  bool inheritOrder = true;                      ///< a package's boxes come after the boxes they inherit from
  bool roomForModules = false;                   ///< a nested module keeps room above it for its name
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_PLACEMENTPROFILE_HPP
