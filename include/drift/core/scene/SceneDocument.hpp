#ifndef DRIFTCORE_SCENE_SCENEDOCUMENT_HPP
#define DRIFTCORE_SCENE_SCENEDOCUMENT_HPP

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/layout/Box.hpp"
#include "drift/core/scene/Node.hpp"
#include "drift/core/scene/Link.hpp"
#include "drift/core/scene/PlacementProfile.hpp"
#include "drift/core/scene/SceneKind.hpp"
#include "drift/core/scene/SceneTag.hpp"
#include "drift/core/scene/DiagramView.hpp"
#include "drift/core/scene/WalkView.hpp"
#include "drift/core/scene/Behaviour.hpp"
#include "drift/core/scene/Tour.hpp"
#include "drift/core/scene/Requirement.hpp"
#include "drift/core/scene/Verification.hpp"
#include "drift/core/scene/RuleView.hpp"

namespace drift {
namespace core {
namespace scene {

/// The scene's document (DS-126), moved from ds (DS-1071): the data the layout, the map, the layers and the formats
/// share. The whole model laid out once, nested, in two variants: every member, public members only. A tool that
/// gives a placement gives each node its measures instead, and the core places it (DS-1334).
struct SceneDocument {
  /// each kind's category, for the viewer to group by (DS-427); written from kinds when the scene declares any (DS-1335)
  std::vector<std::pair<std::string, std::string>> categories;
  std::vector<Node> nodes;
  drift::core::layout::Box world;
  drift::core::layout::Box leanWorld;
  std::vector<Link> links;
  std::vector<DiagramView> diagrams;
  std::map<std::string, std::string> titles;  ///< the title of every requirement and constraint a node links
  std::vector<Behaviour> behaviours;
  std::vector<Tour> tours;
  std::vector<Requirement> requirements;  ///< every requirement and constraint, by id
  std::vector<Verification> verifications;
  std::vector<RuleView> rules;         ///< every rule and definition, with what breaks each
  std::vector<WalkView> walkthroughs;  ///< every walkthrough, its steps in order (DS-471)
  std::vector<std::string> specs;      ///< the root node of each workspace read together (DS-947), as read; written from two (DS-952)
  std::optional<PlacementProfile> placement;  ///< how the tool measures and arranges, when the core places the scene (DS-1334)
  std::vector<SceneKind> kinds;  ///< each word of a node's stereotype, with its role, category and notation (DS-1335)
  std::vector<SceneTag> tags;    ///< each tag word, and whether a label shows it (DS-1335)
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_SCENEDOCUMENT_HPP
