#ifndef DRIFTCORE_SCENE_SCENEVIEW_HPP
#define DRIFTCORE_SCENE_SCENEVIEW_HPP

#include <map>
#include <string>
#include <vector>

#include "drift/core/scene/ViewList.hpp"
#include "drift/core/scene/ViewPerspective.hpp"

namespace drift {
namespace core {
namespace scene {

/// How a tool's reader's page is made (REQ-01826-1): what it offers and the words it says. The core holds none of them.
struct SceneView {
  std::string tool;  ///< the name the page says it is of
  std::vector<ViewPerspective> perspectives;
  std::vector<ViewPerspective> buttons;  ///< the tabs of the open panel, in a page with no bar around it
  std::vector<ViewList> panels;  ///< the bottom bar's
  std::vector<ViewList> card;    ///< the tabs of a box's card
  std::vector<ViewList> counts;  ///< the counts of a closed module, the first ones large
  int large = 0;                 ///< how many of the counts are large
  bool links = false;            ///< whether a box is marked by whether an artefact is linked to it
  std::vector<std::string> relations;        ///< the relation kinds the reader may draw; empty, those of the scene
  std::map<std::string, std::string> words;  ///< what the page writes in each place it names
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_SCENEVIEW_HPP
