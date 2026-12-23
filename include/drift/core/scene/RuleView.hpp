#ifndef DRIFTCORE_SCENE_RULEVIEW_HPP
#define DRIFTCORE_SCENE_RULEVIEW_HPP

#include <string>
#include <utility>
#include <vector>

#include "drift/core/scene/BreachView.hpp"
#include "drift/core/scene/RuleReach.hpp"

namespace drift {
namespace core {
namespace scene {

/// A rule or a definition as the logic perspective shows it: where it is written, what it says, what it
/// answers to and what breaks it.
struct RuleView {
  std::string id;
  std::string kind;  ///< rule, definition or diagnostic: what a tool finds on data, not on the design (DS-1379)
  std::string name;
  std::string title;
  std::string scope;                                       ///< the node it is written in
  std::vector<std::pair<std::string, std::string>> lines;  ///< each clause: its keyword and its text, as written
  std::vector<std::string> requirements;
  std::vector<BreachView> breaches;
  std::string file;
  int line = 0;
  std::vector<std::string> covers;  ///< the nodes what its ranges cover lands on, each once (DS-271)
  std::string level;                ///< how serious a breach is, as an editor marks it: error, warning or information (DS-1375)
  bool held = false;                ///< a box or a member of it declares the rule, not the design at large (DS-1375)
  bool decided = true;              ///< false: a diagnostic with no data to run over, a rule that cannot be read: no breach says nothing (DS-1379)
  std::string state = "";            ///< what the page says of it while nothing breaks it, in the tool's words; "" for the core's (REQ-01826-1)
  std::vector<RuleReach> applies;   ///< the boxes it applies to; a scene where any rule says so lists them on each box (DS-1375)
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_RULEVIEW_HPP
