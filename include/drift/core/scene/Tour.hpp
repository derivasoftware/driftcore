#ifndef DRIFTCORE_SCENE_TOUR_HPP
#define DRIFTCORE_SCENE_TOUR_HPP

#include <string>

namespace drift {
namespace core {
namespace scene {

/// A behaviour a viewer offers to replay: an interface operation or a public method or function.
struct Tour {
  int behaviour = -1;
  std::string group;  ///< interface or method
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_TOUR_HPP
