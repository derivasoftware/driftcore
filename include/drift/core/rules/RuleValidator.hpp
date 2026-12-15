#ifndef DRIFTCORE_RULES_RULEVALIDATOR_HPP
#define DRIFTCORE_RULES_RULEVALIDATOR_HPP

#include <algorithm>
#include <cstddef>
#include <map>
#include <regex>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/finding/CodeRow.hpp"
#include "drift/core/finding/Finding.hpp"
#include "drift/core/finding/Location.hpp"
#include "drift/core/rules/Checks.hpp"
#include "drift/core/rules/ColumnForm.hpp"
#include "drift/core/rules/Formula.hpp"
#include "drift/core/rules/FormulaOf.hpp"
#include "drift/core/rules/IDomain.hpp"
#include "drift/core/rules/INames.hpp"
#include "drift/core/rules/IPlaces.hpp"
#include "drift/core/rules/Literal.hpp"
#include "drift/core/rules/LiteralForm.hpp"
#include "drift/core/rules/RuleCode.hpp"
#include "drift/core/rules/Solver.hpp"
#include "drift/core/rules/Term.hpp"
#include "drift/core/rules/TermKind.hpp"

namespace drift {
namespace core {
namespace rules {

/// Whether each rule, definition and table is well formed before it is evaluated (DS-1201 T4-1, driftspec's
/// REQ-00097-1, DS-380): everything it names is a kind or relation of the tool's domain or an entity of the facts,
/// every definition it applies takes that many arguments, every variable is bound by a positive literal before
/// anything tests it, and no relation literal can never match. It reads the tool through the seams (IDomain, INames,
/// IPlaces, Checks), the model through the facts F, and the formulas the tool states, and keeps what it finds for the
/// evaluator to take. Every answer is ds's rule validator's, moved: the findings say what ds's said, in its order.
///
/// F reads, beyond the search's surface (FactsSurface.hpp): scopeOf(id), declared(id), written(field),
/// written(field, value) and writtenFields(), as T3's Facts gives them.
template <class F, class Code, class Row = drift::core::finding::CodeRow<Code>>
class RuleValidator {
 public:
  RuleValidator(const IDomain& domain, const INames& names, const IPlaces& places, const F& facts,
                const std::map<std::string, Formula>& formulas, const Checks<Code, Row>& checks)
      : domain_(domain), names_(names), places_(places), facts_(facts), formulas_(formulas), checks_(checks) {}

  /// Whether a formula is well formed; each name it writes and the identity it resolves to ("" when it names nothing)
  /// is added to `out_resolved` in the order it is read.
  bool validate(const std::string& id, const Formula& formula, std::vector<std::pair<std::string, std::string>>& out_resolved);
  /// A relation literal whose bound end is a kind the relation never joins there (NeverMatches, DS-213).
  void checkVacuity(const std::string& id, const Formula& formula);
  /// Whether checkVacuity found a literal of this body, not a negated one, that matches nothing (REQ-00753-1). A body is
  /// known by its address: the evaluator asks with the very Formula objects it validated, never a copy of them.
  bool matchesNothing(const std::vector<Literal>& body) const { return empty_.count(static_cast<const void*>(&body)) > 0; }
  /// What it has found so far, in the order found; the list is left empty.
  std::vector<drift::core::finding::Finding> take();
  /// The patterns the formula it last validated matches against, each as written and compiled once (DS-403); the list
  /// is left empty.
  std::vector<std::pair<std::string, std::regex>> takePatterns();

 private:
  /// Whether what a literal reads, a field or a kind, is one that can be, and compared with a value it can take.
  bool validateRead(const std::string& id, const Literal& l);
  /// The field that exists, declared by a kind or written, one letter from `field`; "" when there is none.
  std::string misspelt(const std::string& field) const;
  /// The variables more than one literal of these bodies uses, or one literal and a name of the formula.
  static std::set<std::string> usedAgain(const std::vector<std::vector<Literal>>& bodies, const std::vector<std::string>& named);
  /// How to write `name` where no definition in scope declares it: "; it is declared as <identity>" for each definition
  /// of that name elsewhere, or "" when there is none (DS-1144).
  std::string declaredElsewhere(const std::string& name) const;
  bool validateBody(const std::string& id, const std::vector<Literal>& body, const std::set<std::string>& again,
                    std::set<std::string>& out_bound, std::set<std::string>& out_told,
                    std::vector<std::pair<std::string, std::string>>& out_resolved);
  /// Whether the pattern a literal matches against is a string that compiles; kept compiled when it does (DS-403).
  bool validatePattern(const std::string& id, const Literal& l);
  /// has(x.f, v) reads a field some kind declares a list of names, or one no kind declares (DS-1142).
  bool validateList(const std::string& id, const Literal& l);
  void report(RuleCode code, const std::string& owner, const std::string& message, const drift::core::finding::Location& at);
  /// One letter added, dropped or changed, or two neighbours swapped; a name is not apart from itself (driftspec's
  /// model::Spelling, which this hint read).
  static bool oneEditApart(const std::string& a, const std::string& b);

  const IDomain& domain_;
  const INames& names_;
  const IPlaces& places_;
  const F& facts_;
  const std::map<std::string, Formula>& formulas_;
  const drift::core::rules::Checks<Code, Row>& checks_;
  std::vector<drift::core::finding::Finding> found_;
  std::set<const void*> empty_;  ///< the bodies with a literal that matches nothing, by their address alone, never read through
  std::vector<std::pair<std::string, std::regex>> patterns_;  ///< compiled since the last takePatterns
};

template <class F, class Code, class Row>
void RuleValidator<F, Code, Row>::report(RuleCode code, const std::string& owner, const std::string& message, const drift::core::finding::Location& at) {
  found_.push_back(checks_.finding(code, owner + " " + message, at, owner));  // the formula is its subject (DS-426)
}

template <class F, class Code, class Row>
std::vector<std::pair<std::string, std::regex>> RuleValidator<F, Code, Row>::takePatterns() {
  std::vector<std::pair<std::string, std::regex>> out;
  out.swap(patterns_);
  return out;
}

template <class F, class Code, class Row>
std::vector<drift::core::finding::Finding> RuleValidator<F, Code, Row>::take() {
  std::vector<drift::core::finding::Finding> out;
  out.swap(found_);
  return out;
}

// Everything a formula names exists in the domain or the facts, every definition it applies takes that many
// arguments, and every variable is bound by a positive literal before anything tests it.
template <class F, class Code, class Row>
bool RuleValidator<F, Code, Row>::validate(const std::string& id, const Formula& formula,
                                      std::vector<std::pair<std::string, std::string>>& out_resolved) {
  const std::string written = facts_.scopeOf(id);
  bool ok = true;
  std::set<std::string> bound;
  std::set<std::string> told;  // the variables said to be unbound: each is said once, not again for what follows (DS-776)
  for (const auto& range : formula.ranges) {
    for (const std::string& kind : range.kinds)
      if (!domain_.isKind(kind)) {
        report(RuleCode::Unknown, id, "ranges over '" + kind + "', which is no kind of the language", range.location);
        ok = false;
      }
    if (!range.scope.empty()) {
      const std::string scope = names_.resolve(range.scope, written);
      if (scope.empty()) {
        // inside a spec that was not read: the rule cannot be decided, and says nothing (REQ-00961-1)
        if (!domain_.intoUnread(range.scope))
          report(RuleCode::Unknown, id, "ranges inside '" + range.scope + "', which nothing declares", range.location);
        ok = false;
      }
      out_resolved.push_back({range.scope, scope});
    }
    bound.insert(range.variable);
  }
  const std::vector<std::string> ranged(bound.begin(), bound.end());
  // a where is followed by every claim and every column, so a variable it shares with one of them is used again
  std::vector<std::vector<Literal>> all = formula.claims;
  std::vector<std::string> named = ranged;
  all.push_back(formula.where);
  for (const auto& column : formula.columns) {
    if (column.form != ColumnForm::Field && column.form != ColumnForm::Property) all.push_back(column.body);  // theirs is in the where
    named.push_back(column.variable);
  }
  if (formula.of == FormulaOf::Table) {
    ok = validateBody(id, formula.where, usedAgain(all, named), bound, told, out_resolved) && ok;
    for (const auto& column : formula.columns) {
      std::set<std::string> inColumn = bound;
      std::set<std::string> toldInColumn = told;
      if (column.form != ColumnForm::Field && column.form != ColumnForm::Property)  // a field column says what it is in the where
        ok = validateBody(id, column.body, usedAgain({formula.where, column.body}, {column.variable}), inColumn, toldInColumn,
                          out_resolved) &&
             ok;
    }
  } else if (formula.of == FormulaOf::Rule) {
    ok = validateBody(id, formula.where, usedAgain(all, named), bound, told, out_resolved) && ok;
    for (const auto& claim : formula.claims) {
      std::set<std::string> inClaim = bound;
      std::set<std::string> toldInClaim = told;
      ok = validateBody(id, claim, usedAgain({formula.where, claim}, ranged), inClaim, toldInClaim, out_resolved) && ok;
    }
  } else {
    const std::string name = facts_.fieldOf(id, "name");
    // what a rule reads of an entity, and has(x.f, v): never a definition (DS-403, DS-1142)
    if (name == "name" || name == "id" || name == "kind" || name == "has") {
      report(RuleCode::Reserved, id,
             "takes the name '" + name + "', which a rule reads as " + (name == "has" ? std::string("has(x.f, v)") : name + "(x)") +
                 ": name it otherwise",
             places_.of(id));
      ok = false;
    }
    for (const auto& c : formula.cases) {
      std::set<std::string> inCase;
      std::set<std::string> toldInCase;
      ok = validateBody(id, c, usedAgain({c}, formula.parameters), inCase, toldInCase, out_resolved) && ok;
      for (const auto& p : formula.parameters) {
        if (inCase.count(p) || toldInCase.count(p) || c.empty()) continue;
        report(RuleCode::Unsafe, id, "leaves its parameter '" + p + "' unbound in one of its cases: name it in a positive literal",
               c.front().location);
        ok = false;
      }
    }
  }
  return ok;
}

// The pattern a value matches is a string, compiled here once for every binding the solver will test (DS-403); one
// that does not compile is a finding at the literal, and the formula is not evaluated.
template <class F, class Code, class Row>
bool RuleValidator<F, Code, Row>::validatePattern(const std::string& id, const Literal& l) {
  const Term& pattern = l.terms[1];
  const std::string& written = pattern.text;
  if (pattern.kind != TermKind::Value || written.size() < 2 || written.front() != '"' || written.back() != '"') {
    report(RuleCode::Pattern, id, "matches against '" + written + "', which is no string: write the pattern in quotes", l.location);
    return false;
  }
  try {
    patterns_.push_back({written, std::regex(written.substr(1, written.size() - 2), std::regex::ECMAScript)});
  } catch (const std::regex_error& e) {
    report(RuleCode::Pattern, id, "matches against " + written + ", which does not compile: " + e.what(), l.location);
    return false;
  }
  return true;
}

// has(x.f, v) reads a list of names: a field some kind declares, as none declares it a list, can never hold v among
// its names (DS-1142); one no kind declares and the facts write is read as written
template <class F, class Code, class Row>
bool RuleValidator<F, Code, Row>::validateList(const std::string& id, const Literal& l) {
  const std::string& field = l.terms[0].field;
  if (!domain_.declares(field) || domain_.isList(field)) return true;
  report(RuleCode::Unknown, id, "reads " + l.terms[0].text + "." + field + " with has, and no kind declares " + field + " a list of names",
         l.location);
  return false;
}

// A relation literal whose end is bound to a kind the relation never leaves or reaches can never match: a rule
// that rests on it is decided by vacuity, always holding or never broken (DS-213). Reported, not refused.
template <class F, class Code, class Row>
void RuleValidator<F, Code, Row>::checkVacuity(const std::string& id, const Formula& formula) {
  std::map<std::string, std::string> kindOf;  // variable -> the kind its range or a kind literal binds it to, by name
  for (const auto& r : formula.ranges)        // a range over several kinds gives its variable none of them (DS-1143)
    if (r.kinds.size() == 1 && domain_.isKind(r.kinds.front())) kindOf[r.variable] = r.kinds.front();
  std::vector<const std::vector<Literal>*> bodies{&formula.where};
  for (const auto& c : formula.claims) bodies.push_back(&c);
  const auto learn = [&](const std::vector<Literal>& body) {
    for (const auto& l : body)
      if (l.form == LiteralForm::Kind && !l.negated && !l.terms.empty() && l.terms[0].kind == TermKind::Variable)
        if (domain_.isKind(l.name)) kindOf.emplace(l.terms[0].text, l.name);
  };
  for (const auto* body : bodies) learn(*body);
  const std::map<std::string, std::string> shared = kindOf;
  const std::size_t together = bodies.size();
  for (const auto& c : formula.cases) bodies.push_back(&c);
  const std::string scope = facts_.scopeOf(id);
  const auto kindOfTerm = [&](const Term& t, std::string* out) {
    if (t.kind == TermKind::Value) return false;
    if (t.kind == TermKind::Variable) {
      const auto it = kindOf.find(t.text);
      if (it == kindOf.end()) return false;
      *out = it->second;
      return true;
    }
    *out = facts_.propertyOf(names_.resolve(t.text, scope), "kind");
    return !out->empty();
  };
  for (std::size_t b = 0; b < bodies.size(); ++b) {
    const auto* body = bodies[b];
    if (b >= together) {  // each case of a definition is alone: what a variable is in one says nothing of another
      kindOf = shared;
      learn(*body);
    }
    for (const auto& l : *body) {
      if (l.form != LiteralForm::Relation || l.terms.size() != 2) continue;
      if (!domain_.isRelation(l.name)) continue;
      for (int end = 0; end < 2; ++end) {
        std::string kind;
        if (!kindOfTerm(l.terms[end], &kind) || domain_.joins(l.name, kind, end == 0)) continue;
        if (!l.negated) empty_.insert(body);  // a not that matches nothing is always true, and leaves the rest to be tested
        found_.push_back(checks_.finding(RuleCode::NeverMatches,
                                         id + " writes '" + l.terms[0].text + " " + l.name + " " + l.terms[1].text + "', and " + l.name +
                                             (end == 0 ? " never leaves " : " never reaches ") + kind + " (" + l.terms[end].text +
                                             "): the literal matches nothing",
                                         l.location, id));
        break;
      }
    }
  }
}

template <class F, class Code, class Row>
bool RuleValidator<F, Code, Row>::oneEditApart(const std::string& a, const std::string& b) {
  if (a == b) return false;
  if (a.size() == b.size()) {
    std::vector<std::size_t> differ;
    for (std::size_t i = 0; i < a.size(); ++i)
      if (a[i] != b[i]) differ.push_back(i);
    if (differ.size() == 1) return true;
    return differ.size() == 2 && differ[1] == differ[0] + 1 && a[differ[0]] == b[differ[1]] && a[differ[1]] == b[differ[0]];
  }
  const std::string& longer = a.size() > b.size() ? a : b;
  const std::string& shorter = a.size() > b.size() ? b : a;
  if (longer.size() != shorter.size() + 1) return false;
  std::size_t i = 0;
  while (i < shorter.size() && shorter[i] == longer[i]) ++i;
  return shorter.compare(i, std::string::npos, longer, i + 1, std::string::npos) == 0;
}

// A field of fewer than three letters is too short to tell a misspelling from another word.
template <class F, class Code, class Row>
std::string RuleValidator<F, Code, Row>::misspelt(const std::string& field) const {
  if (field.size() < 3) return "";
  std::set<std::string> known = facts_.writtenFields();
  known.insert({"name", "id"});
  known.insert(domain_.fields().begin(), domain_.fields().end());  // a family (local.*) is no one name
  for (const auto& k : known)
    if (k.size() >= 3 && oneEditApart(field, k)) return k;
  return "";
}

// A field no kind declares and no entity writes, when it looks like a misspelling, and a value no kind's closed field
// takes, can never be read (REQ-00752-1)
template <class F, class Code, class Row>
bool RuleValidator<F, Code, Row>::validateRead(const std::string& id, const Literal& l) {
  bool ok = true;
  const auto tell = [&](const std::string& message) {
    report(RuleCode::Unknown, id, message, l.location);
    ok = false;
  };
  for (const auto& t : l.terms) {
    if (t.kind != TermKind::Variable || (t.field.empty() && t.property != "kind")) continue;
    bool declared = t.field == "name" || t.field == "id";
    bool closed = !declared;                  // every kind that declares the field closes it
    const bool kinds = t.property == "kind";  // kind(x) is one of the language's kinds
    std::set<std::string> values;
    if (kinds) {
      declared = true;
    } else if (domain_.declares(t.field)) {
      declared = true;
      const std::vector<std::string>* closedTo = domain_.values(t.field);
      closed = closed && closedTo != nullptr;
      if (closedTo) values.insert(closedTo->begin(), closedTo->end());
    }
    if (!declared) {
      // a field nobody writes may come later: it is told only when it looks like a misspelling of one that exists (Owner)
      if (!facts_.written(t.field)) {
        const std::string near = misspelt(t.field);
        if (!near.empty())
          tell("reads the field '" + t.field + "', which no kind declares and nothing writes: it looks like a misspelling of '" + near +
               "'");
      }
      continue;
    }
    if (!closed || (l.form != LiteralForm::Equal && l.form != LiteralForm::NotEqual)) continue;
    for (const auto& other : l.terms) {
      if (other.kind != TermKind::Value || other.text.size() < 3 || other.text.front() != '"') continue;
      const std::string value = other.text.substr(1, other.text.size() - 2);
      const bool can = kinds ? domain_.isKind(value) : values.count(value) > 0;
      if (!can && !facts_.written(t.field, value))  // a value the facts write can be, closed or not
        tell("compares " + (t.field.empty() ? "kind(" + t.text + ")" : t.text + "." + t.field) + " with \"" + value +
             "\", which it never is");
    }
  }
  return ok;
}

template <class F, class Code, class Row>
std::set<std::string> RuleValidator<F, Code, Row>::usedAgain(const std::vector<std::vector<Literal>>& bodies,
                                                        const std::vector<std::string>& named) {
  std::map<std::string, int> uses;  // in how many literals, or as a name of the formula's own
  for (const auto& name : named) ++uses[name];
  for (const auto& body : bodies)
    for (const auto& l : body) {
      std::set<std::string> here;
      for (const auto& t : l.terms)
        if (t.kind == TermKind::Variable) here.insert(t.text);
      for (const auto& name : here) ++uses[name];
    }
  std::set<std::string> out;
  for (const auto& use : uses)
    if (use.second > 1) out.insert(use.first);
  return out;
}

// A name no definition in scope declares may be one declared elsewhere: a table, written outside every package, reaches
// a package's definition by its identity (DS-1144). The finding says how to write it, each identity in the formulas' order.
template <class F, class Code, class Row>
std::string RuleValidator<F, Code, Row>::declaredElsewhere(const std::string& name) const {
  std::vector<std::string> declared;
  for (const auto& f : formulas_)
    if (f.second.of == FormulaOf::Definition && facts_.fieldOf(f.first, "name") == name) declared.push_back(f.first);
  if (declared.empty()) return "";
  std::string out = "; it is declared as " + declared.front();
  for (std::size_t i = 1; i < declared.size(); ++i) out += (i + 1 == declared.size() ? " and " : ", ") + declared[i];
  return out;
}

template <class F, class Code, class Row>
bool RuleValidator<F, Code, Row>::validateBody(const std::string& id, const std::vector<Literal>& body, const std::set<std::string>& again,
                                          std::set<std::string>& out_bound, std::set<std::string>& out_told,
                                          std::vector<std::pair<std::string, std::string>>& out_resolved) {
  bool ok = true;
  const std::string scope = facts_.scopeOf(id);
  for (const auto& l : body) {
    if (l.form == LiteralForm::Relation && !domain_.isRelation(l.name)) {
      report(RuleCode::Unknown, id, "names the relation '" + l.name + "', which the metamodel does not declare", l.location);
      ok = false;
    } else if (l.form == LiteralForm::Kind && !domain_.isKind(l.name)) {
      report(RuleCode::Unknown, id, "names the kind '" + l.name + "', which is no kind of the language", l.location);
      ok = false;
    } else if (l.form == LiteralForm::Matches) {
      ok = validatePattern(id, l) && ok;
    } else if (l.form == LiteralForm::Has) {
      ok = validateList(id, l) && ok;
    } else if (l.form == LiteralForm::Call) {
      const std::string d = names_.resolve(l.name, scope);
      const auto applied = d.empty() ? formulas_.end() : formulas_.find(d);
      if (applied == formulas_.end() || applied->second.of != FormulaOf::Definition) {
        report(RuleCode::Unknown, id, "applies '" + l.name + "', which no definition in scope declares" + declaredElsewhere(l.name),
               l.location);
        ok = false;
      } else {
        out_resolved.push_back({"call:" + l.name, d});
        const std::size_t arity = applied->second.parameters.size();
        if (arity != l.terms.size()) {
          report(RuleCode::Arity, id,
                 "applies " + d + " to " + std::to_string(l.terms.size()) + " arguments; it takes " + std::to_string(arity), l.location);
          found_.back().bound = {d};  // the definition; the tool keeps the declared (DS-1121)
          ok = false;
        }
      }
    }
    ok = validateRead(id, l) && ok;
    for (const auto& t : l.terms) {
      if (t.kind != TermKind::Entity) continue;
      const std::string entity = names_.resolve(t.text, scope);
      if (entity.empty() || (domain_.identityShaped(t.text) && !facts_.declared(entity))) {
        // a name of a spec that was not read: the rule cannot be decided, and says nothing (REQ-00961-1)
        if (!domain_.intoUnread(t.text)) report(RuleCode::Unknown, id, "names '" + t.text + "', which nothing declares", l.location);
        ok = false;
      }
      out_resolved.push_back({t.text, entity});
    }
  }
  // safety: what positive literals bind, to a fixpoint; any variable left is never out_bound
  const auto known = [&](const Term& t) { return t.kind != TermKind::Variable || out_bound.count(t.text); };
  // r.status and name(x) read a text: a word that an = compares with one and nothing else uses is no variable, but a
  // text without its quotes (REQ-00750-1)
  const auto reads = [](const Term& t) { return !t.field.empty() || !t.property.empty(); };
  for (bool changed = true; changed;) {
    changed = false;
    for (const auto& l : body) {
      if (l.negated || Solver<F>::compares(l.form)) continue;
      const bool binds = l.form == LiteralForm::Relation || l.form == LiteralForm::Kind || l.form == LiteralForm::Call ||
                         l.form == LiteralForm::Arg || std::any_of(l.terms.begin(), l.terms.end(), known);  // in and = bind one side from the other
      if (!binds) continue;
      const bool text = l.form == LiteralForm::Equal && std::any_of(l.terms.begin(), l.terms.end(), reads);
      // name(x) and x.field read what x is bound to and never bind x: the entity comes from a positive literal (DS-403, REQ-00349-1)
      for (const auto& t : l.terms)
        if (t.kind == TermKind::Variable && t.property.empty() && t.field.empty() && (!text || again.count(t.text)) &&
            out_bound.insert(t.text).second)
          changed = true;
    }
  }
  for (const auto& l : body)
    for (const auto& t : l.terms)
      if (!known(t) && out_told.insert(t.text).second) {
        report(RuleCode::Unsafe, id,
               "leaves the variable '" + t.text + "' unbound: a negation or a comparison tests only what a positive literal binds" +
                   (!reads(t) && std::any_of(l.terms.begin(), l.terms.end(), reads) ? "; if it is a text, write \"" + t.text + "\"" : ""),
               l.location);
        ok = false;
      }
  return ok;
}

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_RULEVALIDATOR_HPP
