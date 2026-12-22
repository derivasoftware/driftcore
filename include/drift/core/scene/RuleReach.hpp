#ifndef DRIFTCORE_SCENE_RULEREACH_HPP
#define DRIFTCORE_SCENE_RULEREACH_HPP

#include <string>

namespace drift {
namespace core {
namespace scene {

/// A box a rule applies to, and where the box has it from (DS-1375).
struct RuleReach {
  std::string node;  ///< the box
  std::string from;  ///< the box it inherits the rule from, a base or a trait; empty when the rule is its own
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_RULEREACH_HPP
