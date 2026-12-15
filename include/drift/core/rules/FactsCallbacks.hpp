#ifndef DRIFTCORE_RULES_FACTSCALLBACKS_HPP
#define DRIFTCORE_RULES_FACTSCALLBACKS_HPP

#include <functional>
#include <string>

namespace drift {
namespace core {
namespace rules {

/// What the rules' facts answer that is no fact of the model: the evaluation's and the workspace's (DS-1201). The
/// evaluator sets both before any solve; the facts refuse to answer either while it is unset. Neither is called inside
/// a solve.
struct FactsCallbacks {
  /// Whether a rule holds, for a table's holds column: the evaluator's own record of what it broke.
  std::function<bool(const std::string&)> holds;
  /// Whether a name lies in a part of the workspace not read (DS-948): the evaluator forwards the domain's answer.
  std::function<bool(const std::string&)> intoUnread;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_FACTSCALLBACKS_HPP
