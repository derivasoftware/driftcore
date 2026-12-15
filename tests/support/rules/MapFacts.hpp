#ifndef DRIFT_CORE_TEST_RULES_MAPFACTS_HPP
#define DRIFT_CORE_TEST_RULES_MAPFACTS_HPP

// Facts a test writes by hand, for the rule engine's search (drift::core::rules): what a tool's facts would read from
// its model, kept in plain maps. Every member of the facts surface (FactsSurface.hpp), with its meaning, and none of a
// tool's words: kinds, relations, fields and flags are the names the test gives them.
//
// A test declares entities, relates them, writes fields and flags, then calls index(): from then on every name is kept
// once, in the order of the names, where a binding points at it. What the evaluator records (constants, patterns,
// derived tuples) is written after index(), as the evaluator does between solves.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/rules/Extension.hpp"

namespace drift {
namespace core {
namespace test {

using rules::Extension;

class MapFacts {
 public:
  using Name = const std::string*;

  /// An entity of `kind`, held by `scope` ("" for none) through contains.
  void declare(const std::string& kind, const std::string& id, const std::string& scope = "") {
    unindexed();
    kindOf_[id] = kind;
    texts_.insert(id);
    if (!scope.empty()) relate("contains", scope, id);
  }
  /// A pair of a relation, in the order the test states it.
  void relate(const std::string& relation, const std::string& from, const std::string& to) {
    unindexed();
    stated_.push_back({relation, {from, to}});
    texts_.insert(from);
    texts_.insert(to);
  }
  void field(const std::string& id, const std::string& name, const std::string& value) { fields_[id][name] = value; }
  void flag(const std::string& id, const std::string& name) { flags_.insert({id, name}); }
  /// What a call passes: each parameter with the argument in its place.
  void passes(const std::string& call, std::vector<std::pair<std::string, std::string>> args) { args_[call] = std::move(args); }

  /// Keeps every name once, sorted, and reads the relations, the kinds and contains from what was declared.
  void index() {
    names_.assign(texts_.begin(), texts_.end());
    for (const auto& k : kindOf_) {
      auto& members = kinds_[k.second];
      members.push_back(place(k.first));
    }
    for (auto& k : kinds_) std::sort(k.second.begin(), k.second.end(), [](Name a, Name b) { return *a < *b; });
    for (const auto& k : kinds_) kindNames_.push_back(k.first);
    for (const auto& s : stated_) {
      relations_[s.first].push_back({place(s.second.first), place(s.second.second)});
      if (s.first == "contains") {
        parent_[place(s.second.second)] = place(s.second.first);
        children_[place(s.second.first)].push_back(place(s.second.second));
      }
    }
    for (const auto& r : relations_) relationNames_.push_back(r.first);
    indexed_ = true;
  }

  /// What the evaluator records between solves: a name a formula writes resolved, a pattern compiled, a tuple derived.
  void record(const std::string& owner, const std::string& written, const std::string& identity) {
    const Name kept = placeOf(&identity);
    constants_[owner + "\n" + written] = kept ? kept : &*own_.insert(identity).first;
  }
  void learn(const std::string& owner, const std::string& written, const std::string& pattern) {
    patterns_.insert_or_assign(owner + "\n" + written, std::regex(pattern));
  }
  bool derive(const std::string& definition, const std::vector<std::string>& tuple) {
    std::vector<Name> kept;
    for (const std::string& text : tuple) {
      const Name at = placeOf(&text);
      if (!at) throw std::invalid_argument("a derived tuple holds names the facts keep: " + text);
      kept.push_back(at);
    }
    auto it = extensions_.find(definition);
    if (it == extensions_.end()) it = extensions_.emplace(definition, std::make_unique<Extension>(names_)).first;
    return it->second->insert(kept);
  }
  int readers() const { return readers_; }

  // The facts surface.
  Name placeOf(Name name) const {
    const auto it = std::lower_bound(names_.begin(), names_.end(), *name);
    return it == names_.end() || *it != *name ? nullptr : &*it;
  }
  bool same(Name a, Name b) const { return a == b || *a == *b; }
  int kindIndex(const std::string& kind) const { return indexIn(kindNames_, kind); }
  const std::vector<Name>& members(int kind) const {
    return kind < 0 ? none_ : kinds_.at(kindNames_[static_cast<std::size_t>(kind)]);
  }
  const std::vector<Name>& ofKind(const std::string& kind) const { return members(kindIndex(kind)); }
  bool isOfKind(Name id, int kind) const {
    if (kind < 0) return false;
    const auto it = kindOf_.find(*id);
    return it != kindOf_.end() && it->second == kindNames_[static_cast<std::size_t>(kind)];
  }
  bool isOfKind(const std::string& id, const std::string& kind) const { return isOfKind(&id, kindIndex(kind)); }
  int relationIndex(const std::string& relation) const { return indexIn(relationNames_, relation); }
  std::size_t pairs(int relation) const { return relation < 0 ? 0 : pairsOf(relation).size(); }
  template <class Visit>
  bool eachTarget(int relation, Name from, Visit&& visit) const {
    if (relation < 0) return true;
    for (const auto& p : pairsOf(relation))
      if (same(p.first, from) && !visit(p.second)) return false;
    return true;
  }
  template <class Visit>
  bool eachSource(int relation, Name to, Visit&& visit) const {
    if (relation < 0) return true;
    for (const auto& p : pairsOf(relation))
      if (same(p.second, to) && !visit(p.first)) return false;
    return true;
  }
  template <class Visit>
  bool eachPair(int relation, Visit&& visit) const {
    if (relation < 0) return true;
    std::vector<std::pair<Name, Name>> sorted = pairsOf(relation);  // sources in the order of the names
    std::stable_sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return *a.first < *b.first; });
    for (const auto& p : sorted)
      if (!visit(p.first, p.second)) return false;
    return true;
  }
  Name parentOf(Name id) const {
    const Name at = placeOf(id);
    const auto it = at ? parent_.find(at) : parent_.end();
    return it == parent_.end() ? nullptr : it->second;
  }
  template <class Visit>
  bool eachChild(Name id, Visit&& visit) const {
    const Name at = placeOf(id);
    if (!at && !id->empty()) return true;
    if (!at) {  // "": what is at the top
      for (const std::string& name : names_)
        if (!parent_.count(&name) && !visit(&name)) return false;
      return true;
    }
    const auto it = children_.find(at);
    if (it == children_.end()) return true;
    for (const Name kid : it->second)
      if (!visit(kid)) return false;
    return true;
  }
  std::uint32_t heldCount(Name id) const {
    std::uint32_t n = 0;
    eachChild(id, [&](Name kid) {
      n += 1 + heldCount(kid);
      return true;
    });
    return n;
  }
  std::string fieldOf(const std::string& id, const std::string& field) const {
    if (field == "name") return id.substr(id.find_last_of(":@") + 1);
    const auto e = fields_.find(id);
    if (e == fields_.end()) return "";
    const auto f = e->second.find(field);
    return f == e->second.end() ? "" : f->second;
  }
  std::string propertyOf(const std::string& id, const std::string& property) const {
    if (property == "id") return kindOf_.count(id) ? id : "";
    if (property == "kind") {
      const auto it = kindOf_.find(id);
      return it == kindOf_.end() ? "" : it->second;
    }
    if (property == "name") return kindOf_.count(id) ? fieldOf(id, "name") : "";
    return "";
  }
  bool flagged(const std::string& id, const std::string& flag) const { return flags_.count({id, flag}) != 0; }
  std::vector<std::pair<std::string, std::string>> argsTo(const std::string& call) const {
    const auto it = args_.find(call);
    return it == args_.end() ? std::vector<std::pair<std::string, std::string>>{} : it->second;
  }
  Name constantOf(const std::string& owner, const std::string& written) const {
    const auto it = constants_.find(owner + "\n" + written);
    return it == constants_.end() ? nullptr : it->second;
  }
  const std::regex* patternOf(const std::string& owner, const std::string& written) const {
    const auto it = patterns_.find(owner + "\n" + written);
    return it == patterns_.end() ? nullptr : &it->second;
  }
  const Extension* derived(const std::string& definition) const {
    const auto it = extensions_.find(definition);
    return it == extensions_.end() ? nullptr : it->second.get();
  }
  void reading() const { ++readers_; }
  void done() const { --readers_; }

 private:
  void unindexed() const {
    if (indexed_) throw std::logic_error("the facts are written before index()");
  }
  Name place(const std::string& text) const { return placeOf(&text); }
  static int indexIn(const std::vector<std::string>& names, const std::string& name) {
    const auto it = std::find(names.begin(), names.end(), name);
    return it == names.end() ? -1 : static_cast<int>(it - names.begin());
  }
  const std::vector<std::pair<Name, Name>>& pairsOf(int relation) const {
    return relations_.at(relationNames_[static_cast<std::size_t>(relation)]);
  }

  bool indexed_ = false;
  std::set<std::string> texts_;
  std::vector<std::string> names_;  ///< every name once, sorted: where a binding points
  std::set<std::string> own_;       ///< a constant that names nothing declared
  std::map<std::string, std::string> kindOf_;
  std::vector<std::pair<std::string, std::pair<std::string, std::string>>> stated_;
  std::map<std::string, std::vector<Name>> kinds_;
  std::vector<std::string> kindNames_;
  std::map<std::string, std::vector<std::pair<Name, Name>>> relations_;
  std::vector<std::string> relationNames_;
  std::map<Name, Name> parent_;
  std::map<Name, std::vector<Name>> children_;
  std::map<std::string, std::map<std::string, std::string>> fields_;
  std::set<std::pair<std::string, std::string>> flags_;
  std::map<std::string, std::vector<std::pair<std::string, std::string>>> args_;
  std::map<std::string, Name> constants_;
  std::map<std::string, std::regex> patterns_;
  std::map<std::string, std::unique_ptr<Extension>> extensions_;
  std::vector<Name> none_;
  mutable int readers_ = 0;
};

}  // namespace test
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_TEST_RULES_MAPFACTS_HPP
