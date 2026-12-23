#ifndef DRIFTCORE_SCENE_TAGFILTER_HPP
#define DRIFTCORE_SCENE_TAGFILTER_HPP

namespace drift {
namespace core {
namespace scene {

/// What a reader does with a tag word of a scene (DS-1377): nothing; keep the boxes marked with it, the main ones; or
/// keep and light the boxes of a group.
enum class TagFilter { None, Mark, Group };

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_TAGFILTER_HPP
