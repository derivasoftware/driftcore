#ifndef DRIFTCORE_SCENE_LOOKS_HPP
#define DRIFTCORE_SCENE_LOOKS_HPP

#include <string>
#include <utility>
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
  std::vector<int> unmatched;                ///< of the design's layer and those above it: the core's and a tool's
                                             ///< name every word they know, used or not
  /// the look of each kind the viewer draws a relation as, whether the scene has one or not: the core's relation
  /// kinds, which its list shows and whose draw is the reader's default, and "*", several kinds drawn as one; in
  /// byte order by kind, as a record's fields are written (DS-1337)
  std::vector<std::pair<std::string, int>> kinds;
  /// the look of each artefact class the traces panel shows, whether the scene has one or not, by the rules that hold
  /// for it with artefact or kind alone: requirement, constraint, use case and verification; in byte order by class
  /// (DS-1355)
  std::vector<std::pair<std::string, int>> artefacts;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_LOOKS_HPP
