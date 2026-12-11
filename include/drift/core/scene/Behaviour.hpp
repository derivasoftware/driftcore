#ifndef DRIFTCORE_SCENE_BEHAVIOUR_HPP
#define DRIFTCORE_SCENE_BEHAVIOUR_HPP

#include <string>
#include <vector>

#include "drift/core/scene/Call.hpp"

namespace drift {
namespace core {
namespace scene {

/// A sequence walked along one scenario, its calls in order: written once, however many tours
/// pass through it. A tour is a behaviour expanded through the behaviours its calls go on into.
struct Behaviour {
  std::string id;        ///< the subject's node, and / scenario for a named one
  std::string subject;   ///< the node whose behaviour it is
  std::string scenario;  ///< empty for the default path
  std::vector<Call> calls;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_BEHAVIOUR_HPP
