#ifndef DRIFTCORE_SCENE_RESOLVEDSIZES_HPP
#define DRIFTCORE_SCENE_RESOLVEDSIZES_HPP

#include <string>
#include <vector>

namespace drift {
namespace core {
namespace scene {

/// What a scene's size rules make of each node, by its index in the document, before it is placed (DS-1334).
struct ResolvedSizes {
  std::vector<bool> hidden;             ///< whether a rule, or a container or unit that folds it, hides the node
  std::vector<std::string> unitLayout;  ///< a unit's layout: rows, list, table, collapsed, or bar (its head alone, in a container laid out as a list)
  std::vector<std::string> boxLayout;   ///< a module's or package's layout: grid, list or collapsed
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_RESOLVEDSIZES_HPP
