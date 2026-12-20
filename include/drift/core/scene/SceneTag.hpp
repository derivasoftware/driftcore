#ifndef DRIFTCORE_SCENE_SCENETAG_HPP
#define DRIFTCORE_SCENE_SCENETAG_HPP

#include <string>

namespace drift {
namespace core {
namespace scene {

/// A tag word a tool declares, and whether the label the core composes writes it, as «word» or «word value» (DS-1335).
struct SceneTag {
  std::string name;
  bool shown = false;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_SCENETAG_HPP
