#ifndef DRIFTCORE_SCENE_STYLECLAUSE_HPP
#define DRIFTCORE_SCENE_STYLECLAUSE_HPP

#include <string>
#include <vector>

namespace drift {
namespace core {
namespace scene {

/// One key of a rule's selector and the values it accepts, any of them (kind class|dataclass): role, node, kind, tag,
/// visibility, in or id for a node; kind, role, from or to for a relation (DS-1336). A tag's value is its word, or
/// word=value for that value alone.
struct StyleClause {
  std::string key;
  std::vector<std::string> values;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_STYLECLAUSE_HPP
