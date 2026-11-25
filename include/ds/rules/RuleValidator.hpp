#ifndef DRIFTSPEC_RULES_RULEVALIDATOR_HPP
#define DRIFTSPEC_RULES_RULEVALIDATOR_HPP

#include <regex>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "ds/rules/Facts.hpp"
#include "ds/rules/Names.hpp"
#include "ds/graph/Formula.hpp"
#include "ds/graph/Finding.hpp"

namespace ds {
namespace rules {

/// Whether each rule, definition and table is well formed before it is evaluated (REQ-00097-1, DS-380): everything
/// it names exists in the metamodel or the model, every definition it applies takes that many arguments, every
/// variable is bound by a positive literal before anything tests it, and no relation literal can never match. It
/// reads the facts, resolves names with the resolver and keeps what it finds for the evaluator to take.
class RuleValidator {
 public:
  RuleValidator(const Domain& domain, const Facts& facts) : domain_(domain), facts_(facts) {}

  /// Whether a formula is well formed; each name it writes and the identity it resolves to ("" when it names nothing)
  /// is added to `out_resolved` in the order it is read.
  bool validate(const std::string& id, const graph::Formula& formula, std::vector<std::pair<std::string, std::string>>& out_resolved);
  /// A relation literal whose bound end is a kind the relation never joins there (W-RULE-NEVER-MATCHES, DS-213).
  void checkVacuity(const std::string& id, const graph::Formula& formula);
  /// What it has found so far, in the order found; the list is left empty.
  std::vector<graph::Finding> take();
  /// The patterns the formula it last validated matches against, each as written and compiled once (DS-403); the list
  /// is left empty.
  std::vector<std::pair<std::string, std::regex>> takePatterns();

 private:
  bool validateBody(const std::string& id, const std::vector<graph::Literal>& body, std::set<std::string>& out_bound,
                    std::vector<std::pair<std::string, std::string>>& out_resolved);
  /// Whether the pattern a literal matches against is a string that compiles; kept compiled when it does (DS-403).
  bool validatePattern(const std::string& id, const graph::Literal& l);
  void report(graph::RuleCode code, const std::string& owner, const std::string& message, const graph::Location& at);
  /// Whether a relation of the metamodel may leave (or reach) an entity of a kind.
  bool joinsAtEnd(const std::string& relation, kind::KindId kind, bool from) const;

  const Domain& domain_;
  const Facts& facts_;
  std::vector<graph::Finding> found_;
  std::vector<std::pair<std::string, std::regex>> patterns_;  ///< compiled since the last takePatterns
};

}  // namespace rules
}  // namespace ds

#endif  // DRIFTSPEC_RULES_RULEVALIDATOR_HPP
