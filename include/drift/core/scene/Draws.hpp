#ifndef DRIFTCORE_SCENE_DRAWS_HPP
#define DRIFTCORE_SCENE_DRAWS_HPP

namespace drift {
namespace core {
namespace scene {

/// What a perspective draws over the boxes (REQ-01826-1): nothing more, the calls of a behaviour, or the rules.
enum class Draws { Boxes, Calls, Rules };

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_DRAWS_HPP
