#ifndef DRIFTCORE_SCENE_PLACEDSCENE_HPP
#define DRIFTCORE_SCENE_PLACEDSCENE_HPP

#include <map>
#include <string>
#include <vector>

#include "drift/core/layout/Box.hpp"

namespace drift {
namespace core {
namespace scene {

/// A scene placed by the core (DS-1334): each node's box by its index in the document, whether a style hides it, the
/// world that holds what is shown and the width each container's shelves took, for a later placement to follow.
struct PlacedScene {
  std::vector<drift::core::layout::Box> boxes;  ///< by node index; a hidden node's is empty
  std::vector<bool> shown;                      ///< by node index: false when a style hides it
  drift::core::layout::Box world;               ///< what holds every shown box
  std::map<std::string, double> widths;         ///< each container's shelf width, to follow
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_PLACEDSCENE_HPP
