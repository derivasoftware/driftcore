#ifndef DRIFTCORE_SCENE_BREACHVIEW_HPP
#define DRIFTCORE_SCENE_BREACHVIEW_HPP

#include <string>
#include <utility>
#include <vector>

namespace drift {
namespace core {
namespace scene {

/// One binding that breaks a rule, placed: the node it lands on and, for a never, the node of the
/// answer that breaks it (DS-108).
struct BreachView {
  std::string node;  ///< the node of what breaks it, the first thing the rule ranges over
  std::string to;    ///< the node of the answer that breaks a never; empty when none is drawn
  std::vector<std::pair<std::string, std::string>> bindings;
  std::vector<std::pair<std::string, std::string>> witness;
  // a pair with no name is what the tool says of the breach, whole: a page shows it in place of what is bound
  std::string file;
  int line = 0;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_BREACHVIEW_HPP
