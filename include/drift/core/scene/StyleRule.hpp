#ifndef DRIFTCORE_SCENE_STYLERULE_HPP
#define DRIFTCORE_SCENE_STYLERULE_HPP

#include <string>
#include <utility>
#include <vector>

#include "drift/core/scene/StyleClause.hpp"
#include "drift/core/scene/StyleLayer.hpp"

namespace drift {
namespace core {
namespace scene {

/// A rule read (DS-1336): its selector's clauses, all of which must hold, its specificity, its properties in the order
/// written, and where it is written.
struct StyleRule {
  bool link = false;                    ///< a relation's rule (link …), else a node's
  std::vector<StyleClause> clauses;     ///< none for *: every node, or every relation
  int specificity = 0;                  ///< the sum of its keys' weights
  std::vector<std::pair<std::string, std::string>> properties;
  StyleLayer layer = StyleLayer::Design;
  int source = 0;                       ///< the index of its source, in the order the sheet read them
  std::string file;
  int line = 0;                         ///< the file's line it starts on
  std::string selector;                 ///< the selector as written, for a warning and the viewer's trace
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_STYLERULE_HPP
