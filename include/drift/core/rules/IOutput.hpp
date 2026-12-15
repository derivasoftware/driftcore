#ifndef DRIFTCORE_RULES_IOUTPUT_HPP
#define DRIFTCORE_RULES_IOUTPUT_HPP

#include <string>

#include "drift/core/rules/Breach.hpp"
#include "drift/core/rules/Formula.hpp"
#include "drift/core/rules/Tabulated.hpp"

namespace drift {
namespace core {
namespace rules {

/// What the rule engine hands back as it evaluates (DS-1201 T4); the tool keeps it where it keeps its model. The core
/// never writes a tool's model.
class IOutput {
 public:
  virtual ~IOutput() = default;
  /// A break of a rule: every one is handed back, the findings stop at a few (DS-1140).
  virtual void breach(const std::string& rule, Breach breach) = 0;
  /// A table as answered, with what each row stands for (DS-921).
  virtual void tabulate(const std::string& table, Tabulated tabulated) = 0;
  /// An entity a rule's ranges cover: what the rule speaks of (DS-271).
  virtual void speak(const std::string& rule, const std::string& entity) = 0;
  /// A formula with its written names resolved to the entities they name (DS-799).
  virtual void restate(const std::string& id, const Formula& formula) = 0;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_IOUTPUT_HPP
