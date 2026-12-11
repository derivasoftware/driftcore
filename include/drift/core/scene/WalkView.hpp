#ifndef DRIFTCORE_SCENE_WALKVIEW_HPP
#define DRIFTCORE_SCENE_WALKVIEW_HPP

#include <string>
#include <vector>

#include "drift/core/scene/WalkStepView.hpp"

namespace drift {
namespace core {
namespace scene {

/// A walkthrough as the scene carries it (DS-471): from the one record model::Walkthroughs builds.
struct WalkView {
  std::string name;
  std::string title;
  std::vector<WalkStepView> steps;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_WALKVIEW_HPP
