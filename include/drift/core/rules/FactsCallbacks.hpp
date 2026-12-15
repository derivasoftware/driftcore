#ifndef DRIFTCORE_RULES_FACTSCALLBACKS_HPP
#define DRIFTCORE_RULES_FACTSCALLBACKS_HPP

#include <functional>
#include <string>

namespace drift {
namespace core {
namespace rules {

/// What the rules' facts answer that is no fact of the model: the evaluation's (DS-1201). The evaluator sets it before
/// any solve; the facts refuse to answer while it is unset. Not called inside a solve. Whether a name lies where the
/// workspace was not read is the tool's domain's answer (IDomain::intoUnread), asked by the engine, never the facts.
struct FactsCallbacks {
  /// Whether a rule holds, for a table's holds column: the evaluator's own record of what it broke.
  std::function<bool(const std::string&)> holds;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_FACTSCALLBACKS_HPP
