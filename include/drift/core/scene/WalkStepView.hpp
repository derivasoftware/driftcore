#ifndef DRIFTCORE_SCENE_WALKSTEPVIEW_HPP
#define DRIFTCORE_SCENE_WALKSTEPVIEW_HPP

#include <string>
#include <vector>

#include "drift/core/scene/DiagramView.hpp"

namespace drift {
namespace core {
namespace scene {

/// One step of a walkthrough as the scene gives it (DS-471): what it shows, by the name diagrams gives, and what it
/// lights by identity, as the drawing it shows names it (DS-470).
struct WalkStepView {
  std::string title;
  std::string diagram;                 ///< the shown diagram's name, as DiagramView names it
  std::string behaviour;               ///< the behaviour a sequence step replays, X::sequence[/scenario]; "" for none
  std::vector<std::string> focus;      ///< the identities it focuses, as its drawing names them (DS-470)
  std::vector<std::string> highlight;  ///< the identities it highlights
  std::string at;                      ///< the identity its callout points at; "" for none
  std::string text;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_WALKSTEPVIEW_HPP
