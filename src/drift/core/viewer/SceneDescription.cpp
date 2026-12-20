#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include "drift/core/viewer/SceneDescription.hpp"

#include "drift/core/scene/Placer.hpp"

namespace drift {
namespace core {
namespace viewer {

SceneDescription::SceneDescription(const drift::core::scene::SceneDocument& document, const drift::core::scene::IIdentities& identities)
    : document_(document), identities_(identities), landing_(document.nodes, identities) {
  for (size_t i = 0; i < document.nodes.size(); ++i) nodeAt_[document.nodes[i].id] = static_cast<int>(i);
  for (size_t i = 0; i < document.behaviours.size(); ++i) behaviourAt_[document.behaviours[i].id] = static_cast<int>(i);
  for (size_t i = 0; i < document.requirements.size(); ++i) requirementAt_[document.requirements[i].id] = static_cast<int>(i);
  if (document.placement) {  // the core places the scene: hiding private members is a rule, following every member (DS-1334)
    const drift::core::scene::Placer placer(document, *document.placement);
    placed_ = true;
    full_ = placer.place({});
    lean_ = placer.place({{"*", "hide-private", "yes"}}, &full_.widths);
  }
}

int SceneDescription::node(const std::string& id) const {
  const auto at = nodeAt_.find(id);
  return at == nodeAt_.end() ? -1 : at->second;
}

int SceneDescription::requirement(const std::string& id) const {
  const auto at = requirementAt_.find(id);
  return at == requirementAt_.end() ? -1 : at->second;
}

int SceneDescription::behaviourOf(const std::string& sequence) const {
  const std::string scenario = identities_.scenario(sequence);
  const auto at = behaviourAt_.find(landing_.land(identities_.subject(sequence)) + (scenario.empty() ? "" : " / " + scenario));
  return at == behaviourAt_.end() ? -1 : at->second;
}

void SceneDescription::box(const drift::core::layout::Box& b, drift::core::emit::ISink& out_sink) {
  out_sink.beginList().integer(std::lround(b.x)).integer(std::lround(b.y)).integer(std::lround(b.w)).integer(std::lround(b.h)).endList();
}

void SceneDescription::texts(const std::vector<std::string>& texts, drift::core::emit::ISink& out_sink) {
  out_sink.beginList();
  for (const auto& t : texts) out_sink.value(t);
  out_sink.endList();
}

void SceneDescription::pairs(const std::vector<std::pair<std::string, std::string>>& pairs, drift::core::emit::ISink& out_sink) {
  out_sink.beginList();
  for (const auto& p : pairs) out_sink.beginList().value(p.first).value(p.second).endList();
  out_sink.endList();
}

// the profile the scene was placed with, its keys in byte order, for the browser's placer (DS-1349)
void SceneDescription::placement(const drift::core::scene::PlacementProfile& p, drift::core::emit::ISink& out_sink) {
  const auto leaf = [&out_sink](const char* name, const drift::core::scene::LeafMeasures& m) {
    out_sink.field(name).beginRecord().field("fixedW").number(m.fixedW).field("head").number(m.head).field("inset").number(m.inset);
    out_sink.field("maxW").number(m.maxW).field("minH").number(m.minH).field("minW").number(m.minW).field("pad").number(m.pad);
    out_sink.field("rowH").number(m.rowH).field("step").number(m.step).endRecord();
  };
  const auto container = [&out_sink](const char* name, const drift::core::scene::ContainerMeasures& m) {
    out_sink.field(name).beginRecord().field("atLeast").number(m.atLeast).field("bottom").number(m.bottom).field("factor").number(m.factor);
    out_sink.field("gap").number(m.gap).field("left").number(m.left).field("portGap").number(m.portGap).field("portLeft").number(m.portLeft);
    out_sink.field("portTop").number(m.portTop).field("right").number(m.right).field("top").number(m.top).endRecord();
  };
  out_sink.field("placement").beginRecord();
  leaf("iface", p.iface);
  out_sink.field("ifacesFirst").boolean(p.ifacesFirst).field("inheritOrder").boolean(p.inheritOrder).field("inherits");
  texts(p.inherits, out_sink);
  container("module", p.module);
  container("package", p.package);
  out_sink.field("ports").boolean(p.ports);
  container("room", p.room);
  out_sink.field("roomForModules").boolean(p.roomForModules);
  container("root", p.root);
  out_sink.field("sortByHeight").boolean(p.sortByHeight).field("treeDrop").number(p.treeDrop).field("treeGap").number(p.treeGap);
  out_sink.field("trees").boolean(p.trees).field("treesFirst").boolean(p.treesFirst);
  leaf("unit", p.unit);
  out_sink.endRecord();
}

std::string SceneDescription::name() const { return "scene"; }

// The document says how to read itself: every record is an array whose columns "fields" names, and a node, a
// behaviour or a link is named by its index. The keys of the one record with keys, the document itself, are
// written in byte order.
void SceneDescription::say(drift::core::emit::ISink& out_sink) const {
  const drift::core::scene::SceneDocument& doc = document_;
  out_sink.beginRecord().field("behaviours").beginList();
  for (const auto& b : doc.behaviours) {
    out_sink.beginList().integer(node(b.subject)).value(b.scenario).beginList();
    for (const auto& c : b.calls) out_sink.beginList().integer(node(c.to)).value(c.label).integer(c.expands).value(c.result).endList();
    out_sink.endList().endList();
  }
  // each kind's category (DS-427), its kinds in byte order as a record's fields are
  std::vector<std::pair<std::string, std::string>> categories = doc.categories;
  std::sort(categories.begin(), categories.end());
  out_sink.endList().field("categories").beginRecord();
  for (const auto& c : categories) out_sink.field(c.first).value(c.second);
  out_sink.endRecord().field("diagrams").beginList();
  for (const auto& d : doc.diagrams) {
    out_sink.beginList().value(d.name).value(d.kind).beginList();
    for (const auto& n : d.nodes) out_sink.integer(node(n));
    out_sink.endList().endList();
  }
  out_sink.endList().field("fields").beginRecord();
  out_sink.field("behaviour");
  texts({"subject", "scenario", "calls"}, out_sink);
  out_sink.field("breach");
  texts({"node", "to", "bindings", "witness", "file", "line"}, out_sink);
  out_sink.field("call");
  texts({"to", "label", "behaviour", "result"}, out_sink);
  out_sink.field("diagram");
  texts({"name", "kind", "nodes"}, out_sink);
  out_sink.field("link");
  texts({"from", "to", "kind", "count", "multiplicity", "behaviours"}, out_sink);
  out_sink.field("node");
  // language is the last column: appended, so a reader that decodes by the names of the fields reads it or ignores
  // it, and the scene stays version 2 (DS-1264)
  // a placed scene appends each node's measures, for the browser's placer to place it again (DS-1349); a scene the tool
  // placed is written as it was
  if (placed_)
    texts({"id", "kind", "parent", "label", "stereotype", "visibility", "requirements", "full", "lean", "language", "measures"}, out_sink);
  else
    texts({"id", "kind", "parent", "label", "stereotype", "visibility", "requirements", "full", "lean", "language"}, out_sink);
  out_sink.field("requirement");
  texts({"id", "kind", "title", "status", "text", "parent", "scope", "nodes", "signature", "outcomes", "binds"}, out_sink);
  out_sink.field("rule");
  texts({"id", "kind", "name", "title", "scope", "lines", "requirements", "breaches", "file", "line", "covers"}, out_sink);
  const bool walks = !doc.walkthroughs.empty();  // a workspace with none is written as it was (DS-471)
  if (walks) {
    out_sink.field("step");
    texts({"title", "diagram", "behaviour", "focus", "highlight", "at", "text"}, out_sink);
  }
  out_sink.field("tour");
  texts({"behaviour", "group"}, out_sink);
  out_sink.field("verification");
  texts({"id", "title", "status", "method", "tests", "requirements"}, out_sink);
  if (walks) {
    out_sink.field("walkthrough");
    texts({"name", "title", "steps"}, out_sink);
  }
  out_sink.endRecord().field("lean_world");
  box(placed_ ? lean_.world : doc.leanWorld, out_sink);
  out_sink.field("links").beginList();
  for (const auto& l : doc.links) {
    out_sink.beginList().integer(node(l.from)).integer(node(l.to)).value(l.kind).integer(l.count).value(l.multiplicity).beginList();
    for (const auto& s : l.sequences) {  // a sequence id, X::sequence or X::sequence/scenario, as the behaviour it is
      const int b = behaviourOf(s);
      if (b >= 0) out_sink.integer(b);
    }
    out_sink.endList().endList();
  }
  out_sink.endList().field("nodes").beginList();
  for (size_t i = 0; i < doc.nodes.size(); ++i) {
    const auto& n = doc.nodes[i];
    out_sink.beginList().value(n.id).value(n.kind).integer(node(n.parent)).value(n.label).value(n.stereotype).value(n.visibility);
    texts(n.requirements, out_sink);
    box(placed_ ? full_.boxes[i] : n.full, out_sink);
    if (placed_ ? lean_.shown[i] : n.lean)
      box(placed_ ? lean_.boxes[i] : n.leanBox, out_sink);
    else
      out_sink.null();
    out_sink.value(n.language);
    if (placed_) {
      const auto& m = n.measures;
      out_sink.beginList().number(m.head).number(m.text).number(m.name).number(m.pad).endList();
    }
    out_sink.endList();
  }
  out_sink.endList();
  if (placed_) placement(*doc.placement, out_sink);
  out_sink.field("requirements").beginList();
  for (const auto& r : doc.requirements) {
    out_sink.beginList().value(r.id).value(r.kind).value(r.title).value(r.status).value(r.text).integer(requirement(r.parent));
    out_sink.integer(node(r.scope)).beginList();
    for (const auto& n : r.nodes) out_sink.integer(node(n));
    out_sink.endList().value(r.signature).beginList();
    for (const auto& o : r.outcomes) out_sink.beginList().value(o.name).value(o.returns).value(o.text).endList();
    out_sink.endList().beginList();
    for (const auto& b : r.binds)
      if (requirement(b) >= 0) out_sink.integer(requirement(b));
    out_sink.endList().endList();
  }
  out_sink.endList().field("rules").beginList();
  for (const auto& r : doc.rules) {
    out_sink.beginList().value(r.id).value(r.kind).value(r.name).value(r.title).integer(node(r.scope));
    pairs(r.lines, out_sink);
    texts(r.requirements, out_sink);
    out_sink.beginList();
    for (const auto& b : r.breaches) {
      out_sink.beginList().integer(node(b.node)).integer(node(b.to));
      pairs(b.bindings, out_sink);
      pairs(b.witness, out_sink);
      out_sink.value(b.file).integer(b.line).endList();
    }
    out_sink.endList().value(r.file).integer(r.line).beginList();
    for (const std::string& n : r.covers) out_sink.integer(node(n));  // the nodes it speaks of (DS-271)
    out_sink.endList().endList();
  }
  out_sink.endList();
  if (doc.specs.size() > 1) {  // several workspaces read together: each one's root, as read (DS-952); one is none
    out_sink.field("specs").beginList();
    for (const std::string& s : doc.specs)
      if (node(s) >= 0) out_sink.integer(node(s));
    out_sink.endList();
  }
  out_sink.field("titles").beginRecord();
  for (const auto& t : doc.titles) out_sink.field(t.first).value(t.second);  // a std::map: in byte order
  out_sink.endRecord().field("tours").beginList();
  for (const auto& t : doc.tours) out_sink.beginList().integer(t.behaviour).value(t.group).endList();
  out_sink.endList().field("verifications").beginList();
  for (const auto& v : doc.verifications) {
    out_sink.beginList().value(v.id).value(v.title).value(v.status).value(v.method);
    texts(v.tests, out_sink);
    out_sink.beginList();
    for (const auto& r : v.requirements)
      if (requirement(r) >= 0) out_sink.integer(requirement(r));
    out_sink.endList().endList();
  }
  out_sink.endList().field("version").integer(2);
  if (walks) {
    out_sink.field("walkthroughs").beginList();
    for (const auto& w : doc.walkthroughs) {
      out_sink.beginList().value(w.name).value(w.title).beginList();
      for (const auto& s : w.steps) {
        out_sink.beginList().value(s.title).value(s.diagram).integer(s.behaviour.empty() ? -1 : behaviourOf(s.behaviour));
        texts(s.focus, out_sink);  // by identity, as a drawing's data-id names it (DS-470)
        texts(s.highlight, out_sink);
        out_sink.value(s.at).value(s.text).endList();
      }
      out_sink.endList().endList();
    }
    out_sink.endList();
  }
  out_sink.field("world");
  box(placed_ ? full_.world : doc.world, out_sink);
  out_sink.endRecord();
}

}  // namespace viewer
}  // namespace core
}  // namespace drift
