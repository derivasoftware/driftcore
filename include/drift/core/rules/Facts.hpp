#ifndef DRIFTCORE_RULES_FACTS_HPP
#define DRIFTCORE_RULES_FACTS_HPP

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "drift/core/facts/FactBase.hpp"
#include "drift/core/memory/Csr.hpp"
#include "drift/core/rules/Extension.hpp"
#include "drift/core/rules/FactWords.hpp"
#include "drift/core/rules/FactsCallbacks.hpp"
#include "drift/core/rules/KindFacts.hpp"
#include "drift/core/rules/Range.hpp"
#include "drift/core/rules/RelationFacts.hpp"

namespace drift {
namespace core {
namespace rules {

/// The facts a rule is evaluated over, read from any tool's fact base (DS-1201): what holds what, the declared entities
/// of each kind, by descent through the base kinds when the tool lends them, and every relation both ways. It answers
/// the search's surface (FactsSurface.hpp) and what the validator and the evaluator read, the tool's words lent by
/// role (FactWords); the core names no kind, relation or field of any tool. What is no fact of the model, whether a
/// rule holds, comes from the evaluator (FactsCallbacks); whether a name lies unread is the domain's (IDomain).
class Facts {
 public:
  /// A base kind's name, to every kind under it at any depth.
  using Descent = std::map<std::string, std::vector<std::string>>;

  /// Over a sealed fact base, which it reads and does not keep a copy of, the tool's words, and the base kinds.
  Facts(const drift::core::facts::FactBase& base, FactWords words, Descent descent = {});
  Facts(const Facts&) = delete;  // what it keeps is pointed into

  /// Reads the base into the joins a rule asks for, once: what the solver binds points into what it makes. Every name
  /// is kept once, the names sorted, so a name's place is its id and ids sort as the names do (CST-00710-1). What
  /// holds what is the containment relation, each held once, else the parent an entity was written in.
  void index();
  /// What the evaluator answers for the facts; set before any solve.
  void callbacks(FactsCallbacks callbacks) { callbacks_ = std::move(callbacks); }

  /// The dense id of a name, by its place when it is one the facts keep, else by its text; none when they keep none.
  std::uint32_t idOf(const std::string* name) const;
  /// Where the facts keep a text; nullptr when they keep no such one.
  const std::string* placeOf(const std::string* name) const;
  /// Whether two names are the same: by place when the facts keep both, by text otherwise.
  bool same(const std::string* a, const std::string* b) const { return a == b || (!(kept(a) && kept(b)) && *a == *b); }

  /// The index of a kind, by its name; -1 when no declared entity is of it nor of a kind under it.
  int kindIndex(const std::string& kind) const {
    const auto it = kindIndex_.find(kind);
    return it == kindIndex_.end() ? -1 : it->second;
  }
  /// The declared entities of a kind, by its index, and of every kind under it, in the order of their names.
  const std::vector<const std::string*>& members(int kind) const {
    return kind < 0 ? noMembers_ : kinds_[static_cast<std::size_t>(kind)].members;
  }
  const std::vector<const std::string*>& ofKind(const std::string& kind) const { return members(kindIndex(kind)); }
  /// The declared entities of a kind inside a scope, in ofKind's order and where the facts keep them (DS-503, DS-941).
  const std::vector<const std::string*>& ofKindIn(const std::string& kind, const std::string& scope) const;
  /// Whether an entity is declared and of a kind or of a kind under it: a bit.
  bool isOfKind(const std::string& id, const std::string& kind) const { return isOfKind(&id, kindIndex(kind)); }
  bool isOfKind(const std::string* id, int kind) const {
    if (kind < 0) return false;
    const std::uint32_t at = idOf(id);
    return at != kNone && kinds_[static_cast<std::size_t>(kind)].bits.test(at);
  }
  /// Each entity a range covers: of each of its kinds in the order written (DS-1143), inside `scope` when it is not "".
  template <class Visit>
  void eachRanged(const Range& range, const std::string& scope, Visit&& visit) const {
    for (const std::string& kind : range.kinds)
      for (const std::string* entity : scope.empty() ? ofKind(kind) : ofKindIn(kind, scope)) visit(entity);
  }

  /// The index of a relation, by its name; -1 when the base has none of it.
  int relationIndex(const std::string& relation) const {
    const auto it = relationIndex_.find(relation);
    return it == relationIndex_.end() ? -1 : it->second;
  }
  std::size_t pairs(int relation) const {
    return relation < 0 ? 0 : relations_[static_cast<std::size_t>(relation)].forward.edges();
  }
  /// Each target of `from` by a relation, in the order stated, until `visit` returns false; whether it never did.
  template <class Visit>
  bool eachTarget(int relation, const std::string* from, Visit&& visit) const {
    return relation < 0 || each(relations_[static_cast<std::size_t>(relation)].forward, from, visit);
  }
  template <class Visit>
  bool eachSource(int relation, const std::string* to, Visit&& visit) const {
    return relation < 0 || each(relations_[static_cast<std::size_t>(relation)].backward, to, visit);
  }
  /// Each pair of a relation, its sources in the order of their names, a source's targets in the order stated.
  template <class Visit>
  bool eachPair(int relation, Visit&& visit) const {
    if (relation < 0) return true;
    const drift::core::memory::Csr& forward = relations_[static_cast<std::size_t>(relation)].forward;
    for (std::uint32_t from = 0; from < forward.nodes(); ++from)
      for (const std::uint32_t to : forward.targets(from))
        if (!visit(&names_[from], &names_[to])) return false;
    return true;
  }

  /// What holds an entity, where the facts keep it; nullptr at the top.
  const std::string* parentOf(const std::string* id) const {
    const std::uint32_t at = idOf(id);
    return at == kNone || parent_[at] == kNone ? nullptr : &names_[parent_[at]];
  }
  template <class Visit>
  bool eachChild(const std::string* id, Visit&& visit) const {
    return each(children_, id, visit);
  }
  /// The steps of walking what `id` holds at any depth: an estimate for the solver alone (REQ-00717-1).
  std::uint32_t heldCount(const std::string* id) const {
    const std::uint32_t at = idOf(id);
    return at == kNone ? 0 : held_[at];
  }
  /// Whether `outer` holds `inner`, else is the box it was written in, or holds that box (DS-268).
  bool contains(const std::string& outer, const std::string& inner) const;

  /// A field of an entity: its name, its identity or a field it writes; "" when the base holds none.
  std::string fieldOf(const std::string& id, const std::string& field) const;
  /// Its name, its identity or the name of its kind, as name(x), id(x) and kind(x) read it; "" when the base holds none.
  std::string propertyOf(const std::string& id, const std::string& property) const;
  bool flagged(const std::string& id, const std::string& flag) const;
  /// What a call passes: each parameter of what it calls with the argument in its place, in order.
  std::vector<std::pair<std::string, std::string>> argsTo(const std::string& call) const;
  /// The parent an entity was written in; "" at the top or when the base holds none.
  std::string scopeOf(const std::string& id) const;
  /// Whether an entity is declared, and not only expected.
  bool declared(const std::string& id) const;
  /// Whether some entity writes a field; with a value, that value.
  bool written(const std::string& field) const { return writtenFields_.count(field) > 0; }
  bool written(const std::string& field, const std::string& value) const;
  const std::set<std::string>& writtenFields() const { return writtenFields_; }

  /// Whether a rule holds: the evaluator's answer.
  bool holds(const std::string& rule) const;

  /// What the evaluator resolved, compiled and derived, written between solves only (DS-381).
  void record(const std::string& owner, const std::string& written, const std::string& identity) {
    growing();
    constants_[key(owner, written)] = keep(identity);
  }
  bool constant(const std::string& owner, const std::string& written, std::string& out_identity) const;
  const std::string* constantOf(const std::string& owner, const std::string& written) const {
    const auto it = constants_.find(key(owner, written));
    return it == constants_.end() ? nullptr : it->second;
  }
  void learn(const std::string& owner, const std::string& written, std::regex pattern) {
    growing();
    patterns_.insert_or_assign(key(owner, written), std::move(pattern));
  }
  const std::regex* patternOf(const std::string& owner, const std::string& written) const {
    const auto it = patterns_.find(key(owner, written));
    return it == patterns_.end() ? nullptr : &it->second;
  }
  const Extension* derived(const std::string& definition) const {
    const auto it = extension_.find(definition);
    return it == extension_.end() ? nullptr : &it->second;
  }
  /// Adds a tuple a definition holds for, each name where the facts keep it; true when it is new (DS-770).
  bool derive(const std::string& definition, std::vector<const std::string*> tuple);
  /// Adds `count` rows of `arity` names one after another, as derive adds each (DS-885).
  void deriveRows(const std::string& definition, const std::string* const* rows, std::size_t count, std::size_t arity);
  /// A solve starts reading the facts, and ends; while one reads, the facts refuse to grow (DS-381).
  void reading() const { ++readers_; }
  void done() const { --readers_; }

 private:
  static constexpr std::uint32_t kNone = 0xFFFFFFFFu;  ///< no id
  static std::string key(const std::string& owner, const std::string& written) { return owner + "\n" + written; }
  void growing() const {
    if (readers_) throw std::logic_error("the facts grow only between solves: a binding points into them");
  }
  bool kept(const std::string* name) const {
    const std::less<const std::string*> before;
    return !before(name, names_.data()) && before(name, names_.data() + names_.size());
  }
  const std::string* keep(const std::string& name);
  /// The row of an entity of the base; none() when it holds none.
  std::uint32_t entity(const std::string& id) const { return base_.entityOf(id); }
  /// A value of an entity's row; "" when it carries none.
  std::string valueOf(std::uint32_t row, const std::string& field) const;
  /// Whether a field is one of the tool's words for what an entity is, not a field it writes.
  bool word(const std::string& field) const;
  void indexNames();
  void indexTree();
  void indexKinds();
  void indexRelations();
  void countHeld();
  template <class Visit>
  void eachBoxAround(const std::string& inner, Visit&& visit) const;
  template <class Visit>
  bool each(const drift::core::memory::Csr& reached, const std::string* at, Visit& visit) const {
    const std::uint32_t from = idOf(at);
    if (from == kNone) return true;
    for (const std::uint32_t to : reached.targets(from))
      if (!visit(&names_[to])) return false;
    return true;
  }

  const drift::core::facts::FactBase& base_;
  const FactWords words_;
  const std::map<std::string, std::vector<std::string>> descent_;  ///< a base kind, to every kind under it
  FactsCallbacks callbacks_;
  std::vector<std::string> names_;                      ///< every name, each once, sorted: a name's index is its id
  std::unordered_map<std::string_view, std::uint32_t> ids_;  ///< a name's id, by its text
  std::vector<std::uint32_t> byNameId_;                 ///< by the id of a text in the base's names(): its id here
  drift::core::memory::Bitset expected_;                ///< by id: an entity named somewhere and declared nowhere
  std::unordered_map<std::string, drift::core::memory::Bitset> flags_;  ///< a flag, to the ids that carry it
  std::unordered_set<std::string> others_;              ///< what a formula's names stand for that is no name; never moves
  std::vector<KindFacts> kinds_;                        ///< by kind index
  std::unordered_map<std::string, int> kindIndex_;      ///< by the kind's name
  std::vector<RelationFacts> relations_;                ///< by relation index
  std::unordered_map<std::string, int> relationIndex_;  ///< by the relation's name
  std::vector<std::uint32_t> parent_;                   ///< by id: what holds it
  drift::core::memory::Csr children_;                   ///< by id: what it holds, in the order the tree holds them
  std::vector<std::uint32_t> held_;                     ///< by id: how many it holds at any depth
  std::set<std::string> writtenFields_;                 ///< every field some entity writes
  std::vector<const std::string*> noMembers_;
  std::map<std::string, const std::string*> constants_;
  std::map<std::string, std::regex> patterns_;
  std::map<std::string, Extension> extension_;
  mutable std::map<std::string, std::map<std::string, std::vector<const std::string*>>> inBox_;
  mutable std::size_t readers_ = 0;
  bool read_ = false;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_FACTS_HPP
