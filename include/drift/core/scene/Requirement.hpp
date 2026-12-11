#ifndef DRIFTCORE_SCENE_REQUIREMENT_HPP
#define DRIFTCORE_SCENE_REQUIREMENT_HPP

#include <string>
#include <vector>

#include "drift/core/scene/Outcome.hpp"

namespace drift {
namespace core {
namespace scene {

/// A requirement, a constraint or a use case as a reader of the viewer lists it: what it says, the
/// one it refines (or the use case it specialises), where it is written and the nodes that answer
/// to it (for a use case, the interface operations that realise it).
struct Requirement {
  std::string id;
  std::string kind;  ///< requirement, constraint or usecase
  std::string title;
  std::string status;  ///< draft, approved, obsolete, or empty when not written
  std::string text;
  std::string parent;              ///< the requirement it refines; empty at the top
  std::string scope;               ///< the node it is written in; empty at the top of the workspace
  std::vector<std::string> nodes;  ///< the nodes whose entities answer to it
  std::string signature;           ///< a use case: its contract, name(params) -> returns
  std::vector<Outcome> outcomes;   ///< a use case: its own outcomes
  std::vector<std::string> binds;  ///< a use case: the requirements it is bound by
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_REQUIREMENT_HPP
