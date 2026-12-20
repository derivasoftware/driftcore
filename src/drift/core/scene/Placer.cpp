#include "drift/core/scene/Placer.hpp"

#include <algorithm>
#include <functional>
#include <set>
#include <unordered_map>
#include <utility>

#include "drift/core/layout/Graph.hpp"
#include "drift/core/layout/PackingEngine.hpp"
#include "drift/core/layout/Placement.hpp"

namespace drift {
namespace core {
namespace scene {

using drift::core::layout::Frame;

Placer::Placer(const SceneDocument& document, const PlacementProfile& profile)
    : document_(document), profile_(profile), parent_(document.nodes.size(), -1), kids_(document.nodes.size()),
      bases_(document.nodes.size()) {
  // the last node of an identity is the one a parent or a link names, as the scene's description names it
  std::unordered_map<std::string, int> at;
  for (std::size_t i = 0; i < document.nodes.size(); ++i) at[document.nodes[i].id] = static_cast<int>(i);
  const int n = static_cast<int>(document.nodes.size());
  for (int i = 0; i < n; ++i) {
    const auto p = at.find(document.nodes[i].parent);
    if (!document.nodes[i].parent.empty() && p != at.end()) parent_[i] = p->second;
  }
  // a node whose parents come back to it is placed at the top: a cycle of parents holds no box
  for (int i = 0; i < n; ++i) {
    int a = parent_[i];
    for (int steps = 0; a >= 0 && a != i && steps <= n; ++steps) a = parent_[a];
    if (a == i) parent_[i] = -1;
  }
  for (int i = 0; i < n; ++i)
    if (parent_[i] >= 0) kids_[parent_[i]].push_back(i);
  const std::set<std::string> kinds(profile.inherits.begin(), profile.inherits.end());
  for (const Link& l : document.links) {
    const auto from = at.find(l.from), to = at.find(l.to);
    if (kinds.count(l.kind) && from != at.end() && to != at.end()) bases_[from->second].push_back(to->second);
  }
}

std::string Placer::key(int node) { return "n" + std::to_string(node); }

int Placer::nodeOf(const std::string& key) {
  if (key.size() < 2 || key[0] != 'n') return -1;
  for (std::size_t i = 1; i < key.size(); ++i)
    if (key[i] < '0' || key[i] > '9') return -1;
  return std::stoi(key.substr(1));
}

bool Placer::container(int node) const {
  const std::string& k = document_.nodes[node].kind;
  return k == "package" || k == "module";
}

bool Placer::matches(int node, const std::string& selector) const {
  if (selector == "*") return true;
  if (selector.rfind("id ", 0) == 0) return document_.nodes[node].id == selector.substr(3);
  if (selector.rfind("in ", 0) == 0) {
    const std::string id = selector.substr(3);
    for (int a = parent_[node]; a >= 0; a = parent_[a])
      if (document_.nodes[a].id == id) return true;
  }
  return false;
}

ResolvedSizes Placer::resolve(const std::vector<SizeRule>& rules) const {
  const int n = static_cast<int>(document_.nodes.size());
  ResolvedSizes r{std::vector<bool>(n, false), std::vector<std::string>(n, "rows"), std::vector<std::string>(n, "grid")};
  for (const SizeRule& rule : rules) {  // in order: a later rule wins
    for (int i = 0; i < n; ++i) {
      if (!matches(i, rule.selector)) continue;
      const Node& node = document_.nodes[i];
      if (rule.property == "hide-private" && node.kind == "row" && node.visibility == "-") r.hidden[i] = rule.value == "yes";
      if (rule.property == "layout") (container(i) ? r.boxLayout : r.unitLayout)[i] = rule.value;
    }
  }
  fold(r);
  return r;
}

void Placer::fold(ResolvedSizes& r) const {
  const int n = static_cast<int>(document_.nodes.size());
  // what a container's layout folds or shortens, and what a unit's layout hides
  for (int i = 0; i < n; ++i) {
    for (int a = parent_[i]; a >= 0; a = parent_[a]) {
      if (r.boxLayout[a] == "collapsed") r.hidden[i] = true;
      if (r.boxLayout[a] == "list" && a == parent_[i] && !container(i) && document_.nodes[i].kind != "row") r.unitLayout[i] = "bar";
    }
  }
  for (int i = 0; i < n; ++i) {
    if (document_.nodes[i].kind != "row" || parent_[i] < 0) continue;
    const std::string& l = r.unitLayout[parent_[i]];
    if (l == "collapsed" || l == "bar") r.hidden[i] = true;
  }
}

ResolvedSizes Placer::sizes(const Looks& looks, bool hidePrivate) const {
  const int n = static_cast<int>(document_.nodes.size());
  ResolvedSizes r{std::vector<bool>(n, false), std::vector<std::string>(n, "rows"), std::vector<std::string>(n, "grid")};
  static const std::set<std::string> boxLayouts = {"grid", "list", "collapsed"}, unitLayouts = {"rows", "list", "table", "collapsed"};
  for (int i = 0; i < n && i < static_cast<int>(looks.nodes.size()); ++i) {
    const int set = looks.nodes[i];
    if (set < 0 || set >= static_cast<int>(looks.sets.size())) continue;
    for (const LookValue& v : looks.sets[set]) {
      if (v.property == "hidden") r.hidden[i] = v.value == "yes";
      if (v.property != "layout" || v.inherited >= 0) continue;
      if (container(i) && boxLayouts.count(v.value)) r.boxLayout[i] = v.value;  // a layout a box cannot take is left
      if (!container(i) && unitLayouts.count(v.value)) r.unitLayout[i] = v.value;
    }
  }
  if (hidePrivate)
    for (int i = 0; i < n; ++i)
      if (document_.nodes[i].kind == "row" && document_.nodes[i].visibility == "-") r.hidden[i] = true;
  fold(r);
  return r;
}

Frame Placer::leaf(int node, const ResolvedSizes& r) const {
  const Node& e = document_.nodes[node];
  const LeafMeasures& m = e.kind == "interface" ? profile_.iface : profile_.unit;
  const std::string& lay = r.unitLayout[node];
  const bool headAlone = lay == "collapsed" || lay == "bar";
  std::vector<int> rows;
  if (!headAlone)
    for (int k : kids_[node])
      if (!r.hidden[k] && document_.nodes[k].kind == "row") rows.push_back(k);
  double wide = e.measures.head;
  for (int k : rows) wide = std::max(wide, lay == "list" ? document_.nodes[k].measures.name : document_.nodes[k].measures.text);
  Frame f;
  f.id = key(node);
  f.w = m.fixedW > 0 ? m.fixedW : std::max(m.minW, std::min(m.maxW, wide));
  double y = m.head;
  if (lay == "table" && !rows.empty()) y += m.step;  // the table's header row
  for (int k : rows) {
    Frame row;
    row.id = key(k);
    row.w = m.fixedW > 0 ? m.fixedW - 2 * m.inset : f.w;
    row.h = m.rowH;
    f.kids.push_back(row);
    f.at.push_back({m.fixedW > 0 ? m.inset : 0, y});
    y += m.step;
  }
  const double pad = e.measures.pad >= 0 ? e.measures.pad : m.pad;
  f.h = std::max(m.minH, headAlone ? m.head + pad : y + pad);
  return f;
}

Frame Placer::shelves(const std::string& id, const ContainerMeasures& c) const {
  Frame f;
  f.id = id;
  f.arrangement = Frame::Arrangement::Shelves;
  f.left = c.left, f.top = c.top, f.right = c.right, f.bottom = c.bottom;
  f.gap = c.gap, f.factor = c.factor, f.atLeast = c.atLeast;
  return f;
}

// A base and what inherits from it in one container are one block, the base above the row of its heirs; a unit
// takes the first of its bases that is in the container and does not close a cycle.
std::vector<Frame> Placer::blocks(std::vector<Frame> units) const {
  std::set<int> here;
  for (const Frame& u : units) here.insert(nodeOf(u.id));
  std::map<int, int> base;
  for (const Frame& u : units) {
    const int ui = nodeOf(u.id);
    for (int b : bases_[ui]) {
      if (b == ui || !here.count(b)) continue;
      int up = b;
      while (base.count(up) && up != ui) up = base.at(up);
      if (up == ui) continue;
      base[ui] = b;
      break;
    }
  }
  std::map<int, std::vector<int>> below;
  std::vector<int> written;
  std::map<int, Frame> byNode;
  for (Frame& u : units) {
    const int ui = nodeOf(u.id);
    if (base.count(ui)) below[base[ui]].push_back(ui);
    written.push_back(ui);
    byNode[ui] = std::move(u);
  }
  std::function<Frame(Frame)> tree = [&](Frame b) -> Frame {
    const auto ks = below.find(nodeOf(b.id));
    if (ks == below.end()) return b;
    Frame t;
    t.id = "t" + b.id;
    t.arrangement = Frame::Arrangement::Tree;
    t.gap = profile_.treeGap;
    t.drop = profile_.treeDrop;
    t.kids.push_back(std::move(b));
    for (int k : ks->second) t.kids.push_back(tree(std::move(byNode.at(k))));
    return t;
  };
  std::vector<Frame> out;
  for (int u : written)
    if (!base.count(u)) out.push_back(tree(std::move(byNode.at(u))));
  if (profile_.treesFirst)
    std::stable_sort(out.begin(), out.end(), [](const Frame& a, const Frame& b) {
      const bool at = a.arrangement == Frame::Arrangement::Tree, bt = b.arrangement == Frame::Arrangement::Tree;
      return at && !bt;
    });
  return out;
}

// A package's boxes after one another along inheritance: a box waits for the boxes holding what the units in it
// inherit from, and of the boxes ready the first in the tool's order goes first; a cycle takes the first left.
void Placer::inheritOrder(std::vector<Frame>& boxes) const {
  const int n = static_cast<int>(document_.nodes.size());
  std::vector<int> holder(n, -1);  // by node: the box of `boxes` it lies in
  std::unordered_map<int, int> boxOf;  // the node at the top of each box: a tree's base, a room's module
  for (std::size_t b = 0; b < boxes.size(); ++b) {
    std::string id = boxes[b].id;
    while (!id.empty() && (id[0] == 't' || id[0] == 'r')) id = id.substr(1);
    const int top = nodeOf(id);
    if (top >= 0) boxOf[top] = static_cast<int>(b);
    if (boxes[b].arrangement == Frame::Arrangement::Tree)  // every unit of a tree lies in its block
      for (const Frame& k : boxes[b].kids) {
        std::function<void(const Frame&)> mark = [&](const Frame& f) {
          std::string kid = f.id;
          while (!kid.empty() && kid[0] == 't') kid = kid.substr(1);
          if (nodeOf(kid) >= 0) boxOf[nodeOf(kid)] = static_cast<int>(b);
          if (f.arrangement == Frame::Arrangement::Tree)
            for (const Frame& g : f.kids) mark(g);
        };
        mark(k);
      }
  }
  for (int i = 0; i < n; ++i)
    for (int a = i; a >= 0; a = parent_[a]) {
      const auto it = boxOf.find(a);
      if (it != boxOf.end()) {
        holder[i] = it->second;
        break;
      }
    }
  std::vector<std::set<std::size_t>> waits(boxes.size());
  for (int from = 0; from < n; ++from)
    for (int to : bases_[from]) {
      const int hf = holder[from], ht = holder[to];
      if (hf >= 0 && ht >= 0 && hf != ht) waits[hf].insert(static_cast<std::size_t>(ht));
    }
  std::vector<std::size_t> left(boxes.size());
  std::vector<std::vector<std::size_t>> waitedBy(boxes.size());
  std::set<std::size_t> untaken, ready;
  for (std::size_t i = 0; i < boxes.size(); ++i) {
    left[i] = waits[i].size();
    for (std::size_t j : waits[i]) waitedBy[j].push_back(i);
    untaken.insert(i);
    if (!left[i]) ready.insert(i);
  }
  std::vector<Frame> done;
  while (!untaken.empty()) {
    const std::size_t pick = ready.empty() ? *untaken.begin() : *ready.begin();
    untaken.erase(pick);
    ready.erase(pick);
    done.push_back(std::move(boxes[pick]));
    for (std::size_t i : waitedBy[pick])
      if (--left[i] == 0 && untaken.count(i)) ready.insert(i);
  }
  boxes = std::move(done);
}

Frame Placer::build(int node, const ResolvedSizes& r) const {
  const Node& e = document_.nodes[node];
  if (!container(node)) return leaf(node, r);
  const ContainerMeasures& c = e.kind == "package" ? profile_.package : profile_.module;
  if (r.boxLayout[node] == "collapsed") {  // its head alone
    Frame f;
    f.id = key(node);
    f.w = std::max(c.atLeast, e.measures.head);
    f.h = c.top + c.bottom;
    return f;
  }
  Frame f = shelves(key(node), c);
  if (r.boxLayout[node] == "list") f.arrangement = Frame::Arrangement::Column;
  std::vector<int> kids;
  for (int k : kids_[node])
    if (!r.hidden[k]) kids.push_back(k);
  std::vector<Frame> ifaces, units, boxes;
  for (int k : kids) {
    const std::string& kind = document_.nodes[k].kind;
    if (kind == "interface") ifaces.push_back(build(k, r));
    else if (container(k)) boxes.push_back(build(k, r));
    else if (kind != "row") units.push_back(build(k, r));
  }
  if (profile_.sortByHeight)
    std::stable_sort(units.begin(), units.end(), [](const Frame& a, const Frame& b) { return a.h > b.h; });
  std::vector<Frame> rest = profile_.trees ? blocks(std::move(units)) : std::move(units);
  if (e.kind == "package" && profile_.ports) {
    f.ports = std::move(ifaces);
    ifaces.clear();
    if (!f.ports.empty()) f.left = c.portLeft;
    f.portTop = c.portTop;
    f.portGap = c.portGap;
  }
  if (profile_.ifacesFirst)
    for (Frame& x : ifaces) f.kids.push_back(std::move(x));
  for (Frame& x : rest) f.kids.push_back(std::move(x));
  if (profile_.roomForModules && e.kind == "module")
    for (Frame& x : boxes) {
      Frame room = shelves("r" + x.id, profile_.room);
      room.kids.push_back(std::move(x));
      x = std::move(room);
    }
  for (Frame& x : boxes) f.kids.push_back(std::move(x));
  if (e.kind == "package" && profile_.inheritOrder) inheritOrder(f.kids);
  if (!profile_.ifacesFirst)
    for (Frame& x : ifaces) f.kids.push_back(std::move(x));
  return f;
}

PlacedScene Placer::place(const std::vector<SizeRule>& rules, const std::map<std::string, double>* follow,
                          const std::set<std::string>* isolated) const {
  return placeAs(resolve(rules), follow, isolated);
}

PlacedScene Placer::placeAs(const ResolvedSizes& r, const std::map<std::string, double>* follow,
                          const std::set<std::string>* isolated) const {
  const int n = static_cast<int>(document_.nodes.size());
  // isolating (DS-1349): the nodes kept are those of the isolated identities, a row's unit for a row, and what is inside
  // them; a kept node whose parent is not kept goes to the top, so the boxes around take no room
  std::vector<bool> kept(n, true);
  if (isolated && !isolated->empty()) {
    std::vector<bool> chosen(n, false);
    bool any = false;
    for (int i = 0; i < n; ++i)
      if (isolated->count(document_.nodes[i].id)) {
        const int at = document_.nodes[i].kind == "row" && parent_[i] >= 0 ? parent_[i] : i;
        chosen[at] = any = true;
      }
    if (any)
      for (int i = 0; i < n; ++i) {
        bool in = false;
        for (int a = i; a >= 0 && !in; a = parent_[a]) in = chosen[a];
        kept[i] = in;
      }
  }
  Frame root = shelves("", profile_.root);
  for (int i = 0; i < n; ++i) {
    const bool top = parent_[i] < 0 || !kept[parent_[i]];
    if (top && kept[i] && !r.hidden[i] && document_.nodes[i].kind != "row") root.kids.push_back(build(i, r));  // a row lives in a unit
  }

  drift::core::layout::Graph graph;
  graph.root = &root;
  if (follow) graph.widths = *follow;
  graph.following = follow != nullptr;
  const drift::core::layout::Placement placement = drift::core::layout::PackingEngine().place(graph);

  PlacedScene out;
  out.boxes.assign(n, {});
  out.shown.assign(n, false);
  out.widths = follow ? *follow : placement.widths;
  std::size_t number = 0;  // the engine numbers the frames as the graph is read: each, then its kids, then its ports
  std::function<void(const Frame&)> walk = [&](const Frame& f) {
    const std::size_t at = number++;
    const int i = nodeOf(f.id);
    if (i >= 0 && i < n && at < placement.boxes.size()) {
      out.boxes[i] = placement.boxes[at];
      out.shown[i] = true;
    }
    for (const Frame& k : f.kids) walk(k);
    for (const Frame& k : f.ports) walk(k);
  };
  walk(root);
  bool any = false;
  double x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  for (int i = 0; i < n; ++i) {
    if (!out.shown[i]) continue;
    const drift::core::layout::Box& b = out.boxes[i];
    if (!any) x0 = b.x, y0 = b.y, x1 = b.x + b.w, y1 = b.y + b.h, any = true;
    x0 = std::min(x0, b.x), y0 = std::min(y0, b.y), x1 = std::max(x1, b.x + b.w), y1 = std::max(y1, b.y + b.h);
  }
  out.world = {x0, y0, x1 - x0, y1 - y0};
  return out;
}

}  // namespace scene
}  // namespace core
}  // namespace drift
