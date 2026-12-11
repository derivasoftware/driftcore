#ifndef DRIFTCORE_SCENE_RULEVIEW_HPP
#define DRIFTCORE_SCENE_RULEVIEW_HPP

#include <string>
#include <utility>
#include <vector>

#include "drift/core/scene/BreachView.hpp"

namespace drift {
namespace core {
namespace scene {

/// A rule or a definition as the logic perspective shows it: where it is written, what it says, what it
/// answers to and what breaks it.
struct RuleView {
  std::string id;
  std::string kind;  ///< rule or definition
  std::string name;
  std::string title;
  std::string scope;                                       ///< the node it is written in
  std::vector<std::pair<std::string, std::string>> lines;  ///< each clause: its keyword and its text, as written
  std::vector<std::string> requirements;
  std::vector<BreachView> breaches;
  std::string file;
  int line = 0;
  std::vector<std::string> covers;  ///< the nodes what its ranges cover lands on, each once (DS-271)
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_RULEVIEW_HPP
