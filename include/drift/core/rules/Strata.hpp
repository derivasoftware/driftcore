#ifndef DRIFTCORE_RULES_STRATA_HPP
#define DRIFTCORE_RULES_STRATA_HPP

#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "drift/core/rules/FactsSurface.hpp"
#include "drift/core/rules/Formula.hpp"
#include "drift/core/rules/FormulaOf.hpp"
#include "drift/core/rules/LiteralForm.hpp"

namespace drift {
namespace core {
namespace rules {

/// The order the definitions are computed in (REQ-00096-1, DS-380): a definition sits one stratum above every
/// definition it negates, and within a stratum after those it applies. It reads the formulas, a definition told by
/// its tag (FormulaOf), and what their calls resolve to in the facts.
template <class F>
class Strata {
  static_assert(assertFactsSurface<F>(), "the strata read facts through the facts surface");

 public:
  /// Over the formulas of a model, by the identity of what writes each, and the facts their calls resolve in.
  Strata(const F& facts, const std::map<std::string, Formula>& formulas) : facts_(facts), formulas_(formulas) {}

  /// Places every definition in its stratum. What rests on an invalid definition becomes invalid too, and so does a
  /// rule that applies one; a definition that negates itself through recursion has no stratum. Returns those, in
  /// the order of the definitions, for the evaluator to report.
  std::vector<std::string> stratify(std::set<std::string>& invalid);
  /// The valid definitions of each stratum, lowest first.
  std::map<int, std::vector<std::string>> levels(const std::set<std::string>& invalid) const;
  /// The definitions of one stratum, each after the ones of the stratum it applies; empty when one of them reaches
  /// itself through the others (recursion), which is fixed by passes to its fixpoint instead (DS-338).
  std::vector<std::string> dependencyOrder(const std::vector<std::string>& definitions) const;

 private:
  const F& facts_;
  const std::map<std::string, Formula>& formulas_;
  std::map<std::string, int> stratum_;
};

// A definition sits one stratum above every definition it negates; a negation through recursion has
// no stratum and is an error (the evaluation would not be decided).
template <class F>
std::vector<std::string> Strata<F>::stratify(std::set<std::string>& invalid) {
  std::vector<std::string> definitions;
  for (const auto& f : formulas_) {
    if (f.second.of == FormulaOf::Definition) {
      definitions.push_back(f.first);
      stratum_[f.first] = 0;
    }
  }
  const int ceiling = static_cast<int>(definitions.size());
  for (bool changed = true; changed;) {
    changed = false;
    for (const auto& d : definitions) {
      for (const auto& c : formulas_.at(d).cases)
        for (const auto& l : c) {
          if (l.form != LiteralForm::Call) continue;
          const std::string callee = definitionOf(facts_, d, l.name);
          if (callee.empty()) continue;
          if (invalid.count(callee) && !invalid.count(d)) {
            invalid.insert(d);  // what rests on a broken definition is not evaluated either
            changed = true;
          }
          const int need = stratum_[callee] + (l.negated ? 1 : 0);
          if (stratum_[d] < need && stratum_[d] <= ceiling) {
            stratum_[d] = need;
            changed = true;
          }
        }
    }
  }
  std::vector<std::string> unstratified;
  for (const auto& d : definitions)
    if (stratum_[d] > ceiling) {
      unstratified.push_back(d);
      invalid.insert(d);
    }
  // a rule applying an invalid definition is not evaluated (the definition carries the finding)
  for (const auto& f : formulas_) {
    const auto rests = [&](const std::vector<Literal>& body) {
      for (const auto& l : body)
        if (l.form == LiteralForm::Call && invalid.count(definitionOf(facts_, f.first, l.name))) return true;
      return false;
    };
    bool broken = rests(f.second.where);
    for (const auto& c : f.second.claims) broken = broken || rests(c);
    if (broken) invalid.insert(f.first);
  }
  return unstratified;
}

template <class F>
std::map<int, std::vector<std::string>> Strata<F>::levels(const std::set<std::string>& invalid) const {
  std::map<int, std::vector<std::string>> out;
  for (const auto& s : stratum_)
    if (!invalid.count(s.first)) out[s.second].push_back(s.first);
  return out;
}

template <class F>
std::vector<std::string> Strata<F>::dependencyOrder(const std::vector<std::string>& definitions) const {
  const std::set<std::string> level(definitions.begin(), definitions.end());
  std::map<std::string, std::vector<std::string>> applies;  // what each definition applies within the stratum
  for (const auto& d : definitions)
    for (const auto& c : formulas_.at(d).cases)
      for (const auto& l : c)
        if (l.form == LiteralForm::Call) {
          const std::string callee = definitionOf(facts_, d, l.name);
          if (level.count(callee)) applies[d].push_back(callee);
        }
  std::vector<std::string> order;
  std::map<std::string, int> state;  // 1 while its callees are visited, 2 once placed
  bool cycle = false;
  std::function<void(const std::string&)> visit = [&](const std::string& d) {
    if (state[d] == 2 || cycle) return;
    if (state[d] == 1) {
      cycle = true;  // it reaches itself: recursion
      return;
    }
    state[d] = 1;
    for (const auto& callee : applies[d]) visit(callee);
    state[d] = 2;
    order.push_back(d);
  };
  for (const auto& d : definitions) visit(d);
  return cycle ? std::vector<std::string>{} : order;
}

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_STRATA_HPP
