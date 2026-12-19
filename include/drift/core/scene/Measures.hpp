#ifndef DRIFTCORE_SCENE_MEASURES_HPP
#define DRIFTCORE_SCENE_MEASURES_HPP

namespace drift {
namespace core {
namespace scene {

/// What a node asks of its box, measured by the tool that knows its words and its font (DS-1334): the core places
/// the node from them when the scene carries a placement profile. A width the node does not ask for is 0.
struct Measures {
  double head = 0;  ///< a unit, interface, module or package: the width its head asks for
  double text = 0;  ///< a row: the width its text asks for
  double name = 0;  ///< a row: the width its name alone asks for, when its unit is laid out as a list
  double pad = -1;  ///< a unit: the room below its last row; below 0, the profile's
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_MEASURES_HPP
