#ifndef DRIFTCORE_SCENE_SCENETAG_HPP
#define DRIFTCORE_SCENE_SCENETAG_HPP

#include <string>

#include "drift/core/scene/TagFilter.hpp"

namespace drift {
namespace core {
namespace scene {

/// A tag word a tool declares, whether the label the core composes writes it, as «word» or «word value» (DS-1335), and
/// whether the reader filters the boxes by it (DS-1377).
struct SceneTag {
  std::string name;
  bool shown = false;
  TagFilter filter = TagFilter::None;
  std::string title = "";  ///< what it says of a box, for the reader's button
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_SCENETAG_HPP
