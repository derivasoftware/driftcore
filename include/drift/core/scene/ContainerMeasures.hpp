#ifndef DRIFTCORE_SCENE_CONTAINERMEASURES_HPP
#define DRIFTCORE_SCENE_CONTAINERMEASURES_HPP

namespace drift {
namespace core {
namespace scene {

/// How a tool sizes a box that holds boxes (DS-1334): the room around its shelves, between them and its ports.
struct ContainerMeasures {
  double left = 0;      ///< the room left of its shelves
  double top = 0;       ///< the room above them, where its head is
  double right = 0;     ///< the room right of them
  double bottom = 0;    ///< the room below them
  double gap = 0;       ///< between its children and its shelves
  double factor = 1.6;  ///< the shelves' target is the side of the children's area by it
  double atLeast = 0;   ///< the shelves' target is never narrower
  double portLeft = 0;  ///< the room left of its shelves when it has ports
  double portTop = 0;   ///< where its first port sits
  double portGap = 0;   ///< between its ports
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_CONTAINERMEASURES_HPP
