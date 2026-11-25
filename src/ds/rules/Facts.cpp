#include "ds/rules/Facts.hpp"

namespace ds {
namespace rules {

// The joins a rule asks for (driftcore): every relation under its kind's name and every ancestor's, so `depends(c, x)`
// holds for any relation below depends; the declared entities under their kind's name and every ancestor's, so
// `for c: classifier` ranges over every classifier of every domain. What holds what: contains, else the declared scope.
void Facts::index() {
  const graph::Graph& g = domain_.graph;
  for (const auto& r : g.relations())
    for (const kind::KindId k : g.relationKinds().lineOf(r.kind)) {
      const std::string& name = g.relationKinds().nameOf(k);
      forward_[name].insert({r.from, r.to});
      backward_[name].insert({r.to, r.from});
    }
  for (const auto& pair : g.entities()) {
    const graph::Entity& e = pair.second;
    if (e.expected) continue;
    for (const kind::KindId k : g.kinds().lineOf(e.kind)) byKind_[g.kinds().nameOf(k)].push_back(e.id);
  }
  // what holds what: a contains relation (any below the base), else the scope an entity is declared in
  const std::string& contains = g.relationKinds().nameOf(static_cast<kind::KindId>(kind::BaseRelation::Contains));
  const auto held = forward_.find(contains);
  if (held != forward_.end())
    for (const auto& r : held->second)
      if (parent_.emplace(r.second, r.first).second) children_[r.first].push_back(r.second);
  for (const auto& pair : g.entities()) {
    const graph::Entity& e = pair.second;
    if (parent_.count(e.id) || e.scope.empty() || !g.find(e.scope)) continue;
    parent_.emplace(e.id, e.scope);
    children_[e.scope].push_back(e.id);
  }
}

bool Facts::roleIs(const std::string& id, graph::Role role) const {
  const auto it = domain_.formulas.find(id);
  return it != domain_.formulas.end() && it->second.role == role;
}

bool Facts::kindOf(const std::string& id, kind::KindId& out_kind) const {
  const graph::Entity* e = domain_.graph.find(id);
  if (!e) return false;
  out_kind = e->kind;
  return true;
}

bool Facts::isOfKind(const std::string& id, const std::string& kind) const {
  const graph::Entity* e = domain_.graph.find(id);
  if (!e || e->expected) return false;
  const auto k = domain_.graph.kinds().idOf(kind);
  return k && domain_.graph.kinds().isA(e->kind, *k);
}

std::string Facts::scopeOf(const std::string& id) const {
  const graph::Entity* e = domain_.graph.find(id);
  return e ? e->scope : "";
}

graph::Location Facts::locationOf(const std::string& id) const {
  const graph::Entity* e = domain_.graph.find(id);
  return e ? e->location : graph::Location{};
}

std::string Facts::fieldOf(const std::string& id, const std::string& field) const {
  const graph::Entity* e = domain_.graph.find(id);
  return !e ? "" : field == "name" ? e->name : field == "id" ? e->id : e->field(field);
}

std::string Facts::propertyOf(const std::string& id, const std::string& property) const {
  const graph::Entity* e = domain_.graph.find(id);
  if (!e) return "";
  if (property == "kind") return domain_.graph.kinds().nameOf(e->kind);
  return property == "name" ? e->name : e->id;
}

bool Facts::flagged(const std::string& id, const std::string& flag) const {
  const graph::Entity* e = domain_.graph.find(id);
  return e && e->has(flag);
}

bool Facts::holds(const std::string& rule) const {
  const auto broken = breaches_.find(rule);
  return broken == breaches_.end() || broken->second.empty();
}

bool Facts::contains(const std::string& outer, const std::string& inner) const {
  const std::string* up = parentOf(inner);
  std::string box;
  if (!up) {  // what hangs from no box by contains is in the box it was written in, as the domain reads its scope
    const graph::Entity* e = domain_.graph.find(inner);
    box = !e ? "" : domain_.boxOf ? domain_.boxOf(e->scope) : e->scope;
    if (box.empty()) return false;
    if (box == outer) return true;
    up = parentOf(box);
  }
  for (; up; up = parentOf(*up))
    if (*up == outer) return true;
  return false;
}

std::vector<std::pair<std::string, std::string>> Facts::argsTo(const std::string& call) const {
  return domain_.argsTo ? domain_.argsTo(call) : std::vector<std::pair<std::string, std::string>>{};
}

}  // namespace rules
}  // namespace ds
