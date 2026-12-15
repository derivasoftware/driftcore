#ifndef DRIFTCORE_RULES_SOLVER_HPP
#define DRIFTCORE_RULES_SOLVER_HPP

#include <cstddef>
#include <utility>
#include <regex>
#include <initializer_list>
#include <cstdlib>
#include <algorithm>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "drift/core/rules/CompiledBody.hpp"
#include "drift/core/rules/DistinctAnswers.hpp"
#include "drift/core/rules/Extension.hpp"
#include "drift/core/rules/FactsSurface.hpp"
#include "drift/core/rules/FreshRows.hpp"
#include "drift/core/rules/Variables.hpp"
#include "drift/core/rules/Literal.hpp"
#include "drift/core/rules/LiteralForm.hpp"
#include "drift/core/rules/Term.hpp"
#include "drift/core/rules/TermKind.hpp"

namespace drift {
namespace core {
namespace rules {

/// Answers the body of a formula over the facts (REQ-00096-1, DS-380): every binding of its variables that makes each
/// literal true, the most bound ready literal first. It reads the facts and never the model, so the rule engine runs
/// over facts alone.
///
/// A binding is a vector with one slot per variable of the formula (DS-381), in the order Variables gives them: each
/// slot points at the text its variable is bound to, or is null while unbound. What a slot points at lives in the facts
/// or among the solver's own texts, and neither moves while the evaluation runs, so a candidate copies a few pointers
/// and never a string.
template <class F>
class Solver {
  static_assert(assertFactsSurface<F>(), "the search reads facts through the facts surface");

 public:
  /// Over `facts`. `calls` names the kind whose entities are calls, as the tool writes it: an arg literal with no call
  /// bound walks them; "" for a tool with no calls.
  Solver(const F& facts, std::string calls) : facts_(facts), calls_(std::move(calls)), empty_(text("")) {}

  /// Every answer of `body` that extends `bindings`, bindings of `variables`; `first` stops at the first one.
  /// `selective` breaks a tie between literals equally bound by the fewest facts each could answer from (DS-707): the
  /// same answers, in another order, so only a caller that reads them as a set asks for it.
  std::vector<std::vector<const std::string*>> solve(const std::string& owner, const std::vector<Literal>& body,
                                                     const Variables& variables, const std::vector<const std::string*>& bindings,
                                                     bool first, bool selective = false) const;
  /// One answer of `body` for each binding of `slots`, solved selectively: every other way to a binding of them already
  /// answered is left where it is met (REQ-00720-1).
  /// With `fresh`, one of its calls reads only those tuples, and is answered first (REQ-00755-1).
  /// The answers are kept in `out_answers`, told apart by its slots, in the order they are found (DS-885).
  void solveDistinct(const std::string& owner, const std::vector<Literal>& body, const Variables& variables,
                     DistinctAnswers& out_answers, const FreshRows* fresh = nullptr) const;
  /// Whether a literal tests what is bound and binds nothing: a comparison (!=, <, <=, >, >=), a match against a pattern,
  /// a member's flag (DS-403) or a value among a list's names (DS-1142); it tests only what positive literals bind.
  static bool compares(LiteralForm form);
  /// Whether `list`, a list field as a comparison reads it ("str, list, dict"), holds `value` among its names, each
  /// compared whole: dict is one of "str, dict" and not of "Dictionary" (DS-1142).
  static bool holds(std::string_view list, std::string_view value);
  /// A number written as such, read whole: 150, -2.5; anything else is not one.
  static bool number(const std::string& text, double& out_number);
  /// How a field's text reads in a comparison: a number as it is, any other text as a string written in quotes, the
  /// way a value is written in a rule (DS-268). One place, for the solver and an index over equal fields (DS-940).
  static std::string asCompared(const std::string& field);
  /// How many steps its solves have taken: a body looked at for its next literal, or a candidate tried for a literal
  /// (CST-00719-1). The same design always takes the same.
  std::size_t steps() const { return steps_; }

 private:
  /// The body compiled for `owner`, once, kept by the body's address alone.
  const CompiledBody& compiled(const std::string& owner, const std::vector<Literal>& body, const Variables& variables) const;
  /// The answers of what is left of `body`, extending `work`: one binding the search binds, continues and undoes
  /// (DS-401), the literals done marked and unmarked; false once `first` has its answer.
  bool solveFrom(const std::string& owner, const std::vector<Literal>& body, const CompiledBody& compiled, std::vector<bool>& done,
                 std::vector<const std::string*>& work, bool first, bool selective, DistinctAnswers* distinct, const FreshRows* fresh,
                 std::vector<std::vector<const std::string*>>& out_answers) const;
  /// What answering a literal next costs, as the facts count it (DS-707): nothing for a test, one for a lookup from what
  /// is bound, else the pairs of its relation, the entities of its kind or the tuples of the definition it applies; the
  /// most there is for what it cannot count.
  std::size_t extent(const Literal& literal, const CompiledBody& compiled, std::size_t at,
                     const std::vector<const std::string*>& bindings) const;
  /// Whether a literal can be answered with what is bound; `slots` its terms' slots.
  static bool ready(const Literal& literal, const std::vector<int>& slots, const std::vector<const std::string*>& bindings);
  /// Each answer of one literal, as it reads positively, bound into `work` while `next` continues and undone after
  /// it, in the order the facts give them (DS-401); false when `next` stops the search. Nothing is copied per answer.
  /// `at` is the literal's place in the compiled body: its terms' slots and constants, and its call's definition.
  template <class Next>
  bool answers(const std::string& owner, const Literal& literal, const CompiledBody& compiled, std::size_t at,
               const FreshRows* fresh, std::vector<const std::string*>& work, Next&& next) const;
  /// What a term stands for under `bindings`: a value as written, a bound variable (or a field of it), a constant;
  /// null for a variable not bound yet. `slot` is the term's and `constant` what it stands for when it is a constant,
  /// as compiled.
  const std::string* value(const Term& term, int slot, const std::string* constant,
                           const std::vector<const std::string*>& bindings) const;
  /// What the call at `at` applies holds, null while nothing is derived for it: held once found (DS-885).
  const Extension* extensionOf(const CompiledBody& compiled, std::size_t at) const;
  bool unify(const Term& term, int slot, const std::string* constant, const std::string* entity,
             std::vector<const std::string*>& out_bindings) const;
  /// A text the solver computes or reads from outside the facts, kept once among its own texts.
  const std::string* text(const std::string& text) const { return &*texts_.insert(text).first; }
  /// A value written in a sequence: a number or a string, not a name.
  static bool literal(const std::string& text);
  /// Whether `a` and `z` stand in the comparison: numbers as numbers, anything else equal or not as written.
  static bool compare(LiteralForm form, const std::string& a, const std::string& z);

  const F& facts_;
  const std::string calls_;  ///< the kind of the calls an arg literal reads
  mutable std::unordered_set<std::string> texts_;  ///< what the solver binds from outside the facts: an element never moves
  const std::string* empty_;                       ///< the empty text among them, looked up once (DS-885)
  mutable std::unordered_map<const void*, CompiledBody>
      compiled_;                   ///< each body compiled, by its address, kept with what it was compiled from
  mutable std::size_t steps_ = 0;  ///< counted, never read by a solve
};

template <class F>
bool Solver<F>::compares(LiteralForm form) {
  return form == LiteralForm::NotEqual || form == LiteralForm::Less || form == LiteralForm::LessEqual || form == LiteralForm::Greater || form == LiteralForm::GreaterEqual ||
         form == LiteralForm::Matches || form == LiteralForm::Flag || form == LiteralForm::Has;
}

template <class F>
bool Solver<F>::holds(std::string_view list, std::string_view value) {
  const auto bare = [](std::string_view text) {  // a text as a comparison reads it, its quotes left out
    return text.size() >= 2 && text.front() == '"' && text.back() == '"' ? text.substr(1, text.size() - 2) : text;
  };
  list = bare(list);
  value = bare(value);
  for (std::size_t at = 0; at <= list.size();) {
    const std::size_t comma = std::min(list.find(',', at), list.size());
    std::string_view name = list.substr(at, comma - at);
    while (!name.empty() && name.front() == ' ') name.remove_prefix(1);
    while (!name.empty() && name.back() == ' ') name.remove_suffix(1);
    if (!name.empty() && name == value) return true;
    at = comma + 1;
  }
  return false;
}

template <class F>
bool Solver<F>::number(const std::string& text, double& out_number) {
  if (text.empty()) return false;
  char* end = nullptr;
  out_number = std::strtod(text.c_str(), &end);
  return end == text.c_str() + text.size();
}

template <class F>
bool Solver<F>::literal(const std::string& text) {
  double ignored = 0;
  return number(text, ignored) || (text.size() >= 2 && text.front() == '"' && text.back() == '"');
}

template <class F>
bool Solver<F>::compare(LiteralForm form, const std::string& a, const std::string& z) {
  double x = 0, y = 0;
  const bool numbers = number(a, x) && number(z, y);
  switch (form) {
    case LiteralForm::Equal:
      return numbers ? x == y : a == z;
    case LiteralForm::NotEqual:
      return numbers ? x != y : a != z;
    case LiteralForm::Less:
      return numbers && x < y;
    case LiteralForm::LessEqual:
      return numbers && x <= y;
    case LiteralForm::Greater:
      return numbers && x > y;
    case LiteralForm::GreaterEqual:
      return numbers && x >= y;
    default:
      return false;
  }
}

template <class F>
std::string Solver<F>::asCompared(const std::string& field) {
  double ignored = 0;
  return number(field, ignored) ? field : "\"" + field + "\"";  // a text compares with a string as written
}

template <class F>
const std::string* Solver<F>::value(const Term& term, int slot, const std::string* constant, const std::vector<const std::string*>& bindings) const {
  if (term.kind == TermKind::Value) return constant ? constant : text(term.text);  // compiled once, as a constant is (DS-885)
  if (term.kind == TermKind::Variable) {
    if (slot < 0 || !bindings[slot]) return nullptr;
    if (term.field.empty() && term.property.empty()) return bindings[slot];
    return text(asCompared(term.property.empty() ? facts_.fieldOf(*bindings[slot], term.field)  // a field of what it is bound to (DS-268)
                                                 : facts_.propertyOf(*bindings[slot], term.property)));  // what it is (DS-403)
  }
  return constant;  // what the constant stands for, resolved once when its body was compiled (DS-507)
}

// a literal can be answered once what it tests is bound: a negation or != needs every term, in and =
// one side; a relation, a kind or a definition generates what it does not have
template <class F>
bool Solver<F>::ready(const Literal& literal, const std::vector<int>& slots, const std::vector<const std::string*>& bindings) {
  const std::size_t n = literal.terms.size();
  const auto known = [&](std::size_t i) {
    if (literal.terms[i].kind != TermKind::Variable) return true;
    return slots[i] >= 0 && bindings[slots[i]] != nullptr;
  };
  if (literal.negated || compares(literal.form)) {
    for (std::size_t i = 0; i < n; ++i)
      if (!known(i)) return false;
    return true;
  }
  // name(x) and x.field read what x is bound to: they wait for x, and never bind it (DS-403, REQ-00349-1, DS-777)
  for (std::size_t i = 0; i < n; ++i)
    if ((!literal.terms[i].property.empty() || !literal.terms[i].field.empty()) && !known(i)) return false;
  if (literal.form == LiteralForm::In || literal.form == LiteralForm::Equal) {
    for (std::size_t i = 0; i < n; ++i)
      if (known(i)) return true;
    return false;
  }
  return true;
}

template <class F>
std::vector<std::vector<const std::string*>> Solver<F>::solve(const std::string& owner, const std::vector<Literal>& body, const Variables& variables,
                                    const std::vector<const std::string*>& bindings, bool first, bool selective) const {
  std::vector<std::vector<const std::string*>> out;
  facts_.reading();  // a binding points into the facts: they do not grow while it is made
  std::vector<bool> done(body.size(), false);
  std::vector<const std::string*> work = bindings;
  solveFrom(owner, body, compiled(owner, body, variables), done, work, first, selective, nullptr, nullptr, out);  // compiled once (DS-507)
  facts_.done();
  return out;
}

template <class F>
void Solver<F>::solveDistinct(const std::string& owner, const std::vector<Literal>& body, const Variables& variables,
                           DistinctAnswers& out_answers, const FreshRows* fresh) const {
  std::vector<std::vector<const std::string*>> none;  // a distinct solve keeps its answers where it tells them apart: nothing is copied (DS-885)
  facts_.reading();
  std::vector<bool> done(body.size(), false);
  std::vector<const std::string*> work(variables.size(), nullptr);
  solveFrom(owner, body, compiled(owner, body, variables), done, work, false, true, &out_answers, fresh, none);
  facts_.done();
}

template <class F>
const CompiledBody& Solver<F>::compiled(const std::string& owner, const std::vector<Literal>& body, const Variables& variables) const {
  // kept by the body's address, and what is kept there answers only for the body it was compiled from, with the same
  // owner and slots: a body freed leaves its address to the next, which is compiled again in its place (DS-1116)
  const Variables::Slots& slots = variables.slotsOf(body);
  const auto it = compiled_.find(&body);
  if (it != compiled_.end() && it->second.owner == owner && it->second.slots == slots && Variables::same(it->second.body, body))
    return it->second;
  // each constant looked up in the facts once: the facts record them all before the first solve (DS-507)
  CompiledBody c;
  c.owner = owner;
  c.body = body;
  c.slots = slots;
  for (const auto& l : body) {
    std::vector<const std::string*> constants;
    for (const auto& t : l.terms) {
      const std::string* constant = nullptr;
      if (t.kind == TermKind::Entity) {
        constant = facts_.constantOf(owner, t.text);
        if (!constant) constant = empty_;
      } else if (t.kind == TermKind::Value) {
        constant = text(t.text);  // a value, kept once among the solver's texts: value() reads it without a lookup (DS-885)
      }
      constants.push_back(constant);
    }
    c.constants.push_back(std::move(constants));
    c.calls.push_back(l.form == LiteralForm::Call ? facts_.constantOf(owner, "call:" + l.name) : nullptr);
    c.extensions.push_back(nullptr);
    c.relations.push_back(l.form == LiteralForm::Relation ? facts_.relationIndex(l.name) : -1);
    c.kinds.push_back(l.form == LiteralForm::Kind ? facts_.kindIndex(l.name) : -1);
    // the pattern looked up once, as the constants are: the facts learn every pattern before the first solve (DS-706)
    c.patterns.push_back(l.form == LiteralForm::Matches && l.terms.size() > 1 ? facts_.patternOf(owner, l.terms[1].text) : nullptr);
  }
  return compiled_.insert_or_assign(&body, std::move(c)).first->second;
}

template <class F>
bool Solver<F>::solveFrom(const std::string& owner, const std::vector<Literal>& body, const CompiledBody& compiled,
                       std::vector<bool>& done, std::vector<const std::string*>& bindings, bool first, bool selective, DistinctAnswers* distinct,
                       const FreshRows* fresh, std::vector<std::vector<const std::string*>>& out_answers) const {
  ++steps_;
  if (first && !out_answers.empty()) return false;
  if (distinct && distinct->answered(bindings)) return true;  // another way to an answer kept already (REQ-00720-1)
  const Variables::Slots& slots = compiled.slots;
  // the most bound ready literal first: tests prune before generators multiply
  int best = -1;
  std::size_t bestKnown = 0;
  for (std::size_t i = 0; i < body.size(); ++i) {
    if (done[i] || !ready(body[i], slots[i], bindings)) continue;
    if (fresh && fresh->literal == i) {  // what the pass before found, walked once: the rest is looked up from it
      best = static_cast<int>(i);
      break;
    }
    std::size_t known = 0;
    const auto& terms = body[i].terms;
    for (std::size_t k = 0; k < terms.size(); ++k) {
      const int slot = slots[i][k];
      known += (terms[k].kind != TermKind::Variable || (slot >= 0 && bindings[slot])) ? 1 : 0;
    }
    if (body[i].negated) known += body[i].terms.size() + 1;
    if (selective) {  // the cheapest ready literal: a test first, then a lookup from what is bound, then the fewest facts
      const std::size_t cost = extent(body[i], compiled, i, bindings);
      if (best < 0 || cost < bestKnown) {
        best = static_cast<int>(i);
        bestKnown = cost;
      }
      continue;
    }
    if (best < 0 || known > bestKnown) {
      best = static_cast<int>(i);
      bestKnown = known;
    }
  }
  if (best < 0) {
    if (std::find(done.begin(), done.end(), false) == done.end()) {
      if (distinct)
        distinct->keep(bindings);  // kept where it is told apart, read from there (DS-885)
      else
        out_answers.push_back(bindings);
    }
    return !(first && !out_answers.empty());
  }
  done[best] = true;
  const bool fixed = distinct && distinct->bound(bindings);
  bool enough = false;
  const Literal& l = body[best];
  bool go = true;
  if (l.negated) {
    bool any = false;
    answers(owner, l, compiled, static_cast<std::size_t>(best), fresh, bindings, [&any]() {
      any = true;
      return false;  // one answer is enough to know it is not empty
    });
    if (!any) go = solveFrom(owner, body, compiled, done, bindings, first, selective, distinct, fresh, out_answers);
  } else {
    go = answers(owner, l, compiled, static_cast<std::size_t>(best), fresh, bindings, [&]() {
      const bool on = solveFrom(owner, body, compiled, done, bindings, first, selective, distinct, fresh, out_answers);
      enough = fixed && distinct->answered(bindings);  // the one answer there is: no other way to it is walked
      return on && !enough;
    });
    go = go || enough;  // this walk has what it was for; the one around it goes on
  }
  done[best] = false;
  return go;
}

template <class F>
std::size_t Solver<F>::extent(const Literal& l, const CompiledBody& compiled, std::size_t at, const std::vector<const std::string*>& bindings) const {
  // how many answers it makes from what is bound: a test makes none beyond what it keeps, a lookup a few, a walk all
  constexpr std::size_t kUncounted = static_cast<std::size_t>(-1) / 2;
  constexpr std::size_t kLookup = 2;
  const std::vector<int>& slots = compiled.slots[at];
  std::size_t known = 0;
  for (std::size_t i = 0; i < l.terms.size(); ++i)
    known += (l.terms[i].kind != TermKind::Variable || (slots[i] >= 0 && bindings[slots[i]])) ? 1 : 0;
  const bool all = known == l.terms.size();
  if (l.form == LiteralForm::Matches) return 1;  // a test, but a pattern costs more than a lookup: after the others
  if (l.negated) return 1;                // a test that answers a body of its own
  if (compares(l.form) || l.form == LiteralForm::Equal) return 0;
  switch (l.form) {
    case LiteralForm::Relation: {
      if (all) return 0;
      if (known > 0) return kLookup;
      return facts_.pairs(compiled.relations[at]);
    }
    case LiteralForm::Kind: {
      if (all) return 0;
      return facts_.members(compiled.kinds[at]).size();
    }
    case LiteralForm::Call: {
      if (all) return 0;
      if (known > 0) return kLookup;
      const Extension* ext = extensionOf(compiled, at);
      return ext ? ext->size() : 0;
    }
    case LiteralForm::In:
      if (all) return 0;
      if (!l.terms.empty() && slots[0] >= 0 && bindings[slots[0]]) return 8;                // what holds a: as deep as the boxes go
      if (l.terms.size() > 1 && l.terms[1].field.empty() && l.terms[1].property.empty()) {  // everything a box holds, counted
        const std::string* box = l.terms[1].kind == TermKind::Variable ? (slots[1] >= 0 ? bindings[slots[1]] : nullptr)
                                 : l.terms[1].kind == TermKind::Value
                                     ? nullptr  // a value is no box, though compiled as a constant (DS-885)
                                     : compiled.constants[at][1];
        if (box) return facts_.heldCount(box);
      }
      return kUncounted;
    default:
      return kUncounted;
  }
}

template <class F>
const Extension* Solver<F>::extensionOf(const CompiledBody& compiled, std::size_t at) const {
  const Extension*& held = compiled.extensions[at];
  if (!held) {                       // nothing derived for it yet, or not asked: looked up by name until the facts hold some
    static const std::string kNone;  // a call to no definition asks for "", as a name: never a copy of one (DS-706)
    held = facts_.derived(compiled.calls[at] ? *compiled.calls[at] : kNone);
  }
  return held;
}

template <class F>
bool Solver<F>::unify(const Term& term, int slot, const std::string* constant, const std::string* entity,
                   std::vector<const std::string*>& out_bindings) const {
  if (const std::string* have = value(term, slot, constant, out_bindings)) return facts_.same(have, entity);
  out_bindings[slot] = entity;
  return true;
}

template <class F>
template <class Next>
bool Solver<F>::answers(const std::string& /*owner*/, const Literal& l, const CompiledBody& compiled, std::size_t at,
                     const FreshRows* fresh, std::vector<const std::string*>& bindings, Next&& next) const {
  const std::vector<int>& slots = compiled.slots[at];
  const std::vector<const std::string*>& constants = compiled.constants[at];
  // bind the terms to these texts in place, continue, and undo what was bound: the slots it filled, no more (DS-401)
  int touched[4];
  const auto offer = [&](std::initializer_list<std::pair<std::size_t, const std::string*>> values) {
    ++steps_;
    int n = 0;
    bool fits = true;
    for (const auto& v : values) {
      const Term& t = l.terms[v.first];
      const int slot = t.kind == TermKind::Variable && t.field.empty() && t.property.empty() ? slots[v.first] : -1;
      const bool open = slot >= 0 && !bindings[slot];
      if (!unify(t, slots[v.first], constants[v.first], v.second, bindings)) {
        fits = false;
        break;
      }
      if (open && bindings[slot]) touched[n++] = slot;
    }
    const bool go = fits ? next() : true;
    for (int i = 0; i < n; ++i) bindings[touched[i]] = nullptr;
    return go;
  };
  const std::string* empty = empty_;
  const std::string* a = l.terms.empty() ? nullptr : value(l.terms[0], slots[0], constants[0], bindings);
  const std::string* z = l.terms.size() > 1 ? value(l.terms[1], slots[1], constants[1], bindings) : nullptr;
  const bool hasA = a != nullptr;
  const bool hasZ = z != nullptr;
  switch (l.form) {
    case LiteralForm::Relation: {
      const int relation = compiled.relations[at];
      const bool go =
          hasA   ? facts_.eachTarget(relation, a, [&](const std::string* to) { return offer({{1, to}}); })
          : hasZ ? facts_.eachSource(relation, z, [&](const std::string* from) { return offer({{0, from}}); })
                 : facts_.eachPair(relation, [&](const std::string* from, const std::string* to) { return offer({{0, from}, {1, to}}); });
      if (!go) return false;
      break;
    }
    case LiteralForm::Kind: {
      if (hasA) {
        if (facts_.isOfKind(a, compiled.kinds[at]))
          if (!next()) return false;
        break;
      }
      for (const std::string* id : facts_.members(compiled.kinds[at]))
        if (!offer({{0, id}})) return false;
      break;
    }
    case LiteralForm::In: {
      if (hasA) {  // what holds a, outward
        for (const std::string* up = facts_.parentOf(a); up; up = facts_.parentOf(up))
          if (!offer({{1, up}})) return false;
        break;
      }
      std::vector<const std::string*> stack{hasZ ? z : empty};  // what z holds, inward
      while (!stack.empty()) {
        const std::string* at = stack.back();
        stack.pop_back();
        const bool go = facts_.eachChild(at, [&](const std::string* kid) {
          if (!offer({{0, kid}})) return false;
          stack.push_back(kid);
          return true;
        });
        if (!go) return false;
      }
      break;
    }
    case LiteralForm::Equal:
      if (hasA && hasZ) {
        if (compare(LiteralForm::Equal, *a, *z))
          if (!next()) return false;
      } else if (hasA) {
        if (!offer({{1, a}})) return false;
      } else {
        if (!offer({{0, hasZ ? z : empty}})) return false;
      }
      break;
    case LiteralForm::NotEqual:
    case LiteralForm::Less:
    case LiteralForm::LessEqual:
    case LiteralForm::Greater:
    case LiteralForm::GreaterEqual:
      if (compare(l.form, hasA ? *a : *empty, hasZ ? *z : *empty))
        if (!next()) return false;
      break;
    case LiteralForm::Matches: {                                 // the value, as it reads, against the pattern the validator compiled (DS-403)
      const std::regex* pattern = compiled.patterns[at];  // looked up once (DS-706)
      if (!pattern || !hasA) break;
      const bool quoted = a->size() >= 2 && a->front() == '"' && a->back() == '"';
      const std::size_t cut = quoted ? 1 : 0;  // the subject read in place, its quotes left out: no copy (DS-706)
      if (std::regex_search(a->begin() + cut, a->end() - cut, *pattern))
        if (!next()) return false;
      break;
    }
    case LiteralForm::Has:  // has(x.f, v): v is one of the names the list field holds, as a text compares (DS-1142)
      if (hasA && hasZ && Solver<F>::holds(*a, *z))
        if (!next()) return false;
      break;
    case LiteralForm::Flag:  // `m is abstract`: a flag of what m is bound to (DS-403)
      if (hasA && facts_.flagged(*a, l.name))
        if (!next()) return false;
      break;
    case LiteralForm::Arg: {  // the literal a call passes to the parameter named, as the sequence writes it
      std::vector<const std::string*> calls;
      if (hasA) {
        calls.push_back(a);
      } else {
        calls = facts_.ofKind(calls_);
      }
      for (const std::string* call : calls)
        for (const auto& passed : facts_.argsTo(*call))
          if (passed.first == l.name && literal(passed.second))
            if (!offer({{0, call}, {1, text(passed.second)}})) return false;
      break;
    }
    case LiteralForm::Call: {
      const Extension* ext = extensionOf(compiled, at);  // the definition resolved once (DS-507), its extension held (DS-885)
      if (!ext) break;
      // what the bindings already fix is tested before anything is copied, and a fixed first argument visits only
      // the tuples that begin with it: they lie together in the ordered extension, in the order a full pass meets
      // them (DS-338)
      std::vector<std::pair<std::size_t, const std::string*>> fixed;
      for (std::size_t i = 0; i < l.terms.size(); ++i)
        if (const std::string* v = value(l.terms[i], slots[i], constants[i], bindings)) fixed.push_back({i, v});
      const bool byFirst = !fixed.empty() && fixed.front().first == 0;
      if (ext->size() > 0 && ext->arity() != l.terms.size()) break;
      std::vector<int> set;  // the slots a tuple filled, one buffer for the walk
      const bool only = fresh && fresh->literal == at && !l.negated;
      // a pass reads its answers as a set, so any fixed argument finds its tuples, in whatever order they came in; elsewhere
      // the order is the witness's, and only the first argument finds them
      const std::vector<std::uint32_t>* listed = nullptr;
      if (fresh && !only && !byFirst && !l.negated && !fixed.empty() && ext->size() > 0) {
        for (const auto& f : fixed) {
          const std::string* place = facts_.placeOf(f.second);
          const std::vector<std::uint32_t>& rows = ext->with(f.first, place);
          if (!listed || rows.size() < listed->size()) listed = &rows;
        }
      }
      const std::size_t last = listed ? listed->size() : only ? fresh->to : ext->size();
      for (std::size_t k = listed ? 0 : only ? fresh->from : byFirst ? ext->lowerBound(*fixed.front().second) : 0; k < last; ++k) {
        ++steps_;
        const std::string* const* tuple = listed ? ext->inserted((*listed)[k]) : only ? ext->inserted(k) : ext->row(k);
        if (byFirst && !only && !listed && !facts_.same(tuple[0], fixed.front().second)) break;
        bool fits = true;
        for (std::size_t f = 0; f < fixed.size() && fits; ++f) fits = facts_.same(tuple[fixed[f].first], fixed[f].second);
        if (!fits) continue;
        set.clear();
        for (std::size_t i = 0; i < l.terms.size() && fits; ++i) {
          const Term& t = l.terms[i];
          const int slot = t.kind == TermKind::Variable && t.field.empty() && t.property.empty() ? slots[i] : -1;
          const bool open = slot >= 0 && !bindings[slot];
          fits = unify(t, slots[i], constants[i], tuple[i], bindings);
          if (fits && open && bindings[slot]) set.push_back(slot);
        }
        const bool go = fits ? next() : true;
        for (const int slot : set) bindings[slot] = nullptr;
        if (!go) return false;
      }
      break;
    }
  }
  return true;
}

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_SOLVER_HPP
