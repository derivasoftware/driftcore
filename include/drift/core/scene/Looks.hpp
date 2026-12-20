#ifndef DRIFTCORE_SCENE_LOOKS_HPP
#define DRIFTCORE_SCENE_LOOKS_HPP

#include <vector>

#include "drift/core/scene/LookValue.hpp"

namespace drift {
namespace core {
namespace scene {

/// What a scene's rules make of it (DS-1336): each distinct look once, its properties in byte order, and each node's
/// and each relation's look by its index in that list; the rules that hold for nothing, by their index in the sheet.
struct Looks {
  std::vector<std::vector<LookValue>> sets;  ///< the first is the empty look
  std::vector<int> nodes;                    ///< by node, in the document's order
  std::vector<int> links;                    ///< by relation, in the document's order
  std::vector<int> unmatched;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_LOOKS_HPP
