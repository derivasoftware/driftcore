#ifndef DRIFTCORE_SCENE_VIEWPERSPECTIVE_HPP
#define DRIFTCORE_SCENE_VIEWPERSPECTIVE_HPP

#include <string>

#include "drift/core/scene/Draws.hpp"

namespace drift {
namespace core {
namespace scene {

/// A button of the viewer's toolbar as its tool declares it (REQ-01826-1): a perspective, or what opens a panel in any.
struct ViewPerspective {
  std::string name;
  std::string title;
  std::string help;
  Draws draws = Draws::Boxes;
  std::string opens = "";  ///< the panel it opens; "" for none
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_VIEWPERSPECTIVE_HPP
