#include "drift/core/scene/Cascade.hpp"

#include <algorithm>
#include <functional>
#include <map>
#include <tuple>
#include <unordered_map>

namespace drift {
namespace core {
namespace scene {

Cascade::Cascade(const SceneDocument& document, const StyleSheet& sheet, const std::vector<std::string>& roles)
    : document_(document), sheet_(sheet), roles_(roles), parent_(document.nodes.size(), -1),
      from_(document.links.size(), -1), to_(document.links.size(), -1) {
  std::unordered_map<std::string, int> at;  // the last node of an identity, as the placer reads it
  for (std::size_t i = 0; i < document.nodes.size(); ++i) at[document.nodes[i].id] = static_cast<int>(i);
  const int n = static_cast<int>(document.nodes.size());
  for (int i = 0; i < n; ++i) {
    const auto p = at.find(document.nodes[i].parent);
    if (!document.nodes[i].parent.empty() && p != at.end()) parent_[i] = p->second;
  }
  for (int i = 0; i < n; ++i) {  // a cycle of parents holds nothing: its nodes sit at the top
    int a = parent_[i];
    for (int steps = 0; a >= 0 && a != i && steps <= n; ++steps) a = parent_[a];
    if (a == i) parent_[i] = -1;
  }
  for (std::size_t j = 0; j < document.links.size(); ++j) {
    const auto f = at.find(document.links[j].from), t = at.find(document.links[j].to);
    if (f != at.end()) from_[j] = f->second;
    if (t != at.end()) to_[j] = t->second;
  }
  roles_.resize(document.nodes.size());
  for (int i = 0; i < n; ++i)
    if (roles_[i].empty()) roles_[i] = roleOfKind(document.nodes[i].kind);
}

std::string Cascade::roleOfKind(const std::string& kind) {
  if (kind == "package" || kind == "module") return "container";
  if (kind == "interface" || kind == "iface") return "contract";
  if (kind == "row") return "member";
  return "type";
}

std::string Cascade::roleOfLink(const std::string& kind) {
  if (kind == "inherits") return "hierarchy";
  if (kind == "realises") return "contract";
  if (kind == "owns") return "ownership";
  if (kind == "shares" || kind == "refs" || kind == "uses" || kind == "calls") return "use";
  return "";
}

bool Cascade::holdsForKind(const StyleRule& rule, const std::string& kind) {
  if (!rule.link) return false;
  for (const StyleClause& c : rule.clauses) {
    bool any = false;
    for (const std::string& v : c.values)
      any = any || (c.key == "kind" && v == kind) || (c.key == "role" && !roleOfLink(kind).empty() && roleOfLink(kind) == v);
    if (!any) return false;  // an end names a node, and no node is this relation's
  }
  return true;
}

const std::vector<std::string>& Cascade::linkKinds() {
  // what the page draws a relation as: the core's relation kinds, which its legend shows, and * for several drawn as one;
  // in byte order, as the scene writes a record's fields
  static const std::vector<std::string> kinds = {"*",    "breaks",   "calls", "consumes", "depends", "inherits",
                                                 "owns", "realises", "refs",  "shares",   "uses"};
  return kinds;
}

std::vector<std::string> Cascade::artefactKinds() const {
  std::set<std::string> kinds;
  if (document_.view)
    for (const ViewList& panel : document_.view->panels)
      if (panel.of == ListOf::Artefacts || panel.of == ListOf::Contracts || panel.of == ListOf::Proofs) kinds.insert(panel.kinds.begin(), panel.kinds.end());
  return {kinds.begin(), kinds.end()};
}

bool Cascade::holdsForArtefact(const StyleRule& rule, const std::string& artefact) {
  if (rule.link || rule.clauses.empty()) return false;
  for (const StyleClause& c : rule.clauses) {
    if (c.key != "artefact" && c.key != "kind") return false;
    if (std::find(c.values.begin(), c.values.end(), artefact) == c.values.end()) return false;
  }
  return true;
}

bool Cascade::within(int node, const std::string& id) const {
  for (int a = node; a >= 0; a = parent_[a])
    if (document_.nodes[a].id == id) return true;
  return false;
}

bool Cascade::clause(const StyleClause& c, int node) const {
  const Node& n = document_.nodes[node];
  for (const std::string& v : c.values) {
    if (c.key == "role" && roles_[node] == v) return true;
    if (c.key == "node" && (n.kind == v || (v == "interface" && n.kind == "iface"))) return true;
    if (c.key == "kind" && n.stereotype == v) return true;
    if (c.key == "visibility" && n.visibility == v) return true;
    if (c.key == "id" && n.id == v) return true;
    if (c.key == "in" && parent_[node] >= 0 && within(parent_[node], v)) return true;
    if (c.key == "tag") {
      const auto eq = v.find('=');
      const std::string word = v.substr(0, eq), value = eq == std::string::npos ? "" : v.substr(eq + 1);
      for (const Tag& t : n.tags)
        if (t.name == word && (eq == std::string::npos || t.value == value)) return true;
    }
  }
  return false;
}

bool Cascade::linkClause(const StyleClause& c, int link) const {
  const Link& l = document_.links[link];
  for (const std::string& v : c.values) {
    if (c.key == "kind" && l.kind == v) return true;
    if (c.key == "role" && roleOfLink(l.kind) == v) return true;
    if (c.key == "from" && from_[link] >= 0 && within(from_[link], v)) return true;
    if (c.key == "to" && to_[link] >= 0 && within(to_[link], v)) return true;
  }
  return false;
}

bool Cascade::holds(const StyleRule& rule, int node) const {
  if (rule.link) return false;
  for (const StyleClause& c : rule.clauses)
    if (!clause(c, node)) return false;
  return true;
}

bool Cascade::holdsForLink(const StyleRule& rule, int link) const {
  if (!rule.link) return false;
  for (const StyleClause& c : rule.clauses)
    if (!linkClause(c, link)) return false;
  return true;
}

Looks Cascade::resolve() const {
  const std::vector<StyleRule>& rules = sheet_.rules();
  // the rules in the order they apply: layer, then specificity, then as written
  std::vector<int> order(rules.size());
  for (std::size_t i = 0; i < rules.size(); ++i) order[i] = static_cast<int>(i);
  std::stable_sort(order.begin(), order.end(), [&rules](int a, int b) {
    if (rules[a].layer != rules[b].layer) return rules[a].layer < rules[b].layer;
    return rules[a].specificity < rules[b].specificity;
  });
  std::vector<bool> used(rules.size(), false);
  const int n = static_cast<int>(document_.nodes.size());

  Looks out;
  out.sets.emplace_back();
  std::map<std::vector<std::tuple<std::string, std::string, int, int>>, int> index;
  index[{}] = 0;
  const auto keep = [&](const std::map<std::string, LookValue>& look) {
    std::vector<std::tuple<std::string, std::string, int, int>> key;
    std::vector<LookValue> values;
    for (const auto& [p, v] : look) {  // a std::map: the properties in byte order
      key.emplace_back(p, v.value, v.rule, v.inherited);
      values.push_back(v);
    }
    const auto at = index.find(key);
    if (at != index.end()) return at->second;
    const int made = static_cast<int>(out.sets.size());
    index.emplace(std::move(key), made);
    out.sets.push_back(std::move(values));
    return made;
  };

  // each node after its parent, so what it inherits is resolved first
  std::vector<std::map<std::string, LookValue>> looks(n);
  std::vector<bool> done(n, false);
  std::function<void(int)> resolveNode = [&](int i) {
    if (done[i]) return;
    done[i] = true;
    const int p = parent_[i];
    if (p >= 0) resolveNode(p);
    std::map<std::string, LookValue>& look = looks[i];
    for (int r : order) {
      if (!holds(rules[r], i)) continue;
      used[r] = true;
      for (const auto& [prop, value] : rules[r].properties) look[prop] = {prop, value, r, -1};
    }
    if (p < 0) return;
    for (const char* inherited : {"text", "dim"}) {
      const auto own = look.find(inherited), up = looks[p].find(inherited);
      if (own == look.end() && up != looks[p].end()) {
        LookValue v = up->second;
        if (v.inherited < 0) v.inherited = p;
        look[inherited] = v;
      }
    }
    const auto hidden = looks[p].find("hidden");
    if (hidden != looks[p].end() && hidden->second.value == "yes") {  // nothing inside a hidden node undoes it
      LookValue v = hidden->second;
      if (v.inherited < 0) v.inherited = p;
      look["hidden"] = v;
    }
  };
  out.nodes.resize(n);
  for (int i = 0; i < n; ++i) resolveNode(i);
  for (int i = 0; i < n; ++i) out.nodes[i] = keep(looks[i]);

  out.links.resize(document_.links.size());
  for (std::size_t j = 0; j < document_.links.size(); ++j) {
    std::map<std::string, LookValue> look;
    for (int r : order) {
      if (!holdsForLink(rules[r], static_cast<int>(j))) continue;
      used[r] = true;
      for (const auto& [prop, value] : rules[r].properties) look[prop] = {prop, value, r, -1};
    }
    out.links[j] = keep(look);
  }
  for (const std::string& kind : linkKinds()) {
    std::map<std::string, LookValue> look;
    for (int r : order) {
      if (!holdsForKind(rules[r], kind)) continue;
      if (kind == "*" || kind == "depends") used[r] = true;  // only those the page draws in place of the scene's relations
      for (const auto& [prop, value] : rules[r].properties) look[prop] = {prop, value, r, -1};
    }
    out.kinds.emplace_back(kind, keep(look));
  }
  // each artefact class a declared panel names, as the rules that name it say (DS-1355, REQ-01759-2)
  for (const std::string& kind : artefactKinds()) {
    std::map<std::string, LookValue> look;
    for (int r : order) {
      if (!holdsForArtefact(rules[r], kind)) continue;
      used[r] = true;
      for (const auto& [prop, value] : rules[r].properties) look[prop] = {prop, value, r, -1};
    }
    out.artefacts.emplace_back(kind, keep(look));
  }
  // the core's layer and a tool's say how every word they know looks, there or not: a rule of theirs that matches
  // nothing is no news (DS-1337)
  for (std::size_t r = 0; r < rules.size(); ++r)
    if (!used[r] && rules[r].layer >= StyleLayer::Design) out.unmatched.push_back(static_cast<int>(r));
  return out;
}

}  // namespace scene
}  // namespace core
}  // namespace drift
