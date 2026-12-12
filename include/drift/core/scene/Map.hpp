#ifndef DRIFTCORE_SCENE_MAP_HPP
#define DRIFTCORE_SCENE_MAP_HPP

#include <map>
#include <set>
#include <string>
#include <vector>

#include "drift/core/scene/IIdentities.hpp"
#include "drift/core/scene/Node.hpp"

namespace drift {
namespace core {
namespace scene {

/// The boxes placed and where each identity of the model lands among them (DS-126, moved from ds by DS-1071): built
/// once from what the layout placed, read by every layer and by the scene's description.
class Map {
 public:
  Map(const std::vector<Node>& nodes, const IIdentities& identities);
  /// The node that stands for a model identity: itself, a function's signature row, or the nearest
  /// enclosing node; a behaviour stands for its subject. "" when nothing on the map does.
  std::string land(std::string id) const;
  bool has(const std::string& id) const;
  /// The node a node is drawn inside; "" at the top.
  std::string parentOf(const std::string& id) const;

 private:
  const IIdentities& identities_;
  std::set<std::string> ids_;
  std::map<std::string, std::string> parent_;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_MAP_HPP
