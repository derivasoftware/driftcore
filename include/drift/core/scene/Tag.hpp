#ifndef DRIFTCORE_SCENE_TAG_HPP
#define DRIFTCORE_SCENE_TAG_HPP

#include <string>

namespace drift {
namespace core {
namespace scene {

/// A node's tag: a word its tool declares, with a value when the word asks for one (layer core, perspective logic),
/// so a style picks it as a fact and not as text inside a label (DS-1335).
struct Tag {
  std::string name;
  std::string value;  ///< "" when the word takes none
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_TAG_HPP
