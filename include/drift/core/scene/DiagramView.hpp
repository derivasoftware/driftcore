#ifndef DRIFTCORE_SCENE_DIAGRAMVIEW_HPP
#define DRIFTCORE_SCENE_DIAGRAMVIEW_HPP

#include <string>
#include <vector>

namespace drift {
namespace core {
namespace scene {

/// A diagram of the workspace and the nodes it shows, so a viewer can say where a box or a relation is drawn.
struct DiagramView {
  std::string name;
  std::string kind;
  std::vector<std::string> nodes;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_DIAGRAMVIEW_HPP
