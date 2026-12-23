#ifndef DRIFTCORE_SCENE_LISTKEEP_HPP
#define DRIFTCORE_SCENE_LISTKEEP_HPP

namespace drift {
namespace core {
namespace scene {

/// What a filter keeps of a list (REQ-01826-1): all of it, what no proof covers, what no box answers to, or what is not
/// approved yet.
enum class ListKeep { All, Unproved, Unlinked, Draft };

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_LISTKEEP_HPP
