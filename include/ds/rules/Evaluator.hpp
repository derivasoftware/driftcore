#ifndef DRIFTSPEC_RULES_EVALUATOR_HPP
#define DRIFTSPEC_RULES_EVALUATOR_HPP

#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "ds/rules/Facts.hpp"
#include "ds/rules/Names.hpp"
#include "ds/rules/RuleValidator.hpp"
#include "ds/rules/Solver.hpp"
#include "ds/rules/Strata.hpp"
#include "ds/rules/Variables.hpp"
#include "ds/graph/Formula.hpp"
#include "ds/graph/Finding.hpp"

namespace ds {
namespace rules {

/// Evaluates the structural rules over the model (REQ-00096-1): Datalog with stratified negation over
/// a finite model, so every rule is decided. A definition is computed bottom-up to its fixpoint; a
/// rule is broken by every binding of its ranges where its holds has no answer, or its never has one.
/// It directs (DS-380): the facts read the model, the validator checks each formula, the strata order the
/// definitions and the solver answers bodies over the facts; it writes what the rules say into the model.
class Evaluator {
 public:
  /// Evaluates over a domain's graph and formulas, asking the domain what a name means (driftcore).
  explicit Evaluator(const Domain& domain);

  /// Validate every formula, compute the definitions and report each rule that the model breaks.
  /// Evaluate every rule: the findings come back; the breaches and the tables are kept, to read after.
  std::vector<graph::Finding> run();
  /// The bindings that break each rule, by the rule's identity.
  const std::map<std::string, std::vector<graph::Breach>>& breaches() const { return breaches_; }
  /// The tables answered, by the identity of the formula that writes each.
  const std::map<std::string, graph::Tabulated>& tables() const { return tables_; }

 private:
  /// How many findings a broken rule gets before the rest are counted in one; every breach is kept.
  static constexpr std::size_t kReportsPerRule = 10;

  void computeDefinitions();
  void evaluateRule(const std::string& id, const graph::Formula& formula);
  /// A table (DS-268): a row per binding of its ranges that passes its where, a cell per column.
  void tabulate(const std::string& id, const graph::Formula& formula);
  void report(graph::RuleCode code, const std::string& owner, const std::string& message, const graph::Location& at);
  /// What a never's answer went through in each definition its claim applies (DS-438): the first case of the
  /// definition that holds for the arguments the answer gives, as the bindings that case adds, "(depends: m = a::k)";
  /// "" when no definition is applied, or the case that holds binds nothing beyond its parameters.
  std::string through(const std::string& owner, const std::vector<graph::Literal>& claim, const Variables& variables,
                      const std::vector<const std::string*>& answer) const;
  /// Bindings as the message of a finding writes them: x = a, y = b.
  static std::string describe(const std::vector<std::pair<std::string, std::string>>& bindings);

  const Domain& domain_;
  std::map<std::string, std::vector<graph::Breach>> breaches_;  ///< before the facts, which read it
  std::map<std::string, graph::Tabulated> tables_;
  Facts facts_;
  RuleValidator validator_;
  Strata strata_;
  Solver solver_;
  std::vector<graph::Finding> found_;
  std::set<std::string> invalid_;               ///< formulas with an error: not evaluated
  std::map<std::string, Variables> variables_;  ///< each formula's variables and their slots (DS-381)
};

}  // namespace rules
}  // namespace ds

#endif
