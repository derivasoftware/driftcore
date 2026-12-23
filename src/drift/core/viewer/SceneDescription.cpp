#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "drift/core/viewer/SceneDescription.hpp"

#include "drift/core/scene/Cascade.hpp"
#include "drift/core/scene/Placer.hpp"
#include "drift/core/viewer/Assets.hpp"

namespace drift {
namespace core {
namespace viewer {

SceneDescription::SceneDescription(const drift::core::scene::SceneDocument& document, const drift::core::scene::IIdentities& identities)
    : document_(document), identities_(identities), landing_(document.nodes, identities) {
  for (size_t i = 0; i < document.nodes.size(); ++i) nodeAt_[document.nodes[i].id] = static_cast<int>(i);
  for (size_t i = 0; i < document.behaviours.size(); ++i) behaviourAt_[document.behaviours[i].id] = static_cast<int>(i);
  for (size_t i = 0; i < document.requirements.size(); ++i) requirementAt_[document.requirements[i].id] = static_cast<int>(i);
  // the core places every scene: hiding private members is a rule, following every member (DS-1334, DS-1348)
  const drift::core::scene::Placer placer(document, document.placement);
  if (!document.kinds.empty() || !document.tags.empty()) words_.emplace(document);  // roles, tags and parts (DS-1335)
  // the style sources read and resolved, the core's layer first in every scene (DS-1337) and a tool's naming only the
  // words its scene declares; the placer takes hidden and layout from the looks (DS-1336)
  sources_.push_back({drift::core::scene::StyleLayer::Core, "core.style", 1, Assets::coreStyle()});
  sources_.insert(sources_.end(), document.styles.begin(), document.styles.end());
  std::set<std::string> declared;
  for (const auto& k : document.kinds) declared.insert(k.name);
  for (const auto& t : document.tags) declared.insert(t.name);
  if (document.view)  // the artefact classes its panels name (REQ-01759-2)
    for (const auto& panel : document.view->panels) declared.insert(panel.kinds.begin(), panel.kinds.end());
  if (words_)
    sheet_.emplace(sources_, declared);
  else
    sheet_.emplace(sources_);  // a scene that declares no word has nothing to hold a tool's layer to
  std::vector<std::string> roles;
  if (words_)
    for (const auto& n : document.nodes) roles.push_back(drift::core::scene::Vocabulary::word(words_->role(n)));
  looks_ = drift::core::scene::Cascade(document, *sheet_, roles).resolve();
  full_ = placer.placeAs(placer.sizes(looks_));
  lean_ = placer.placeAs(placer.sizes(looks_, true), &full_.widths);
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

// a node's role, its tags (each "word" or "word value") and a row's parts, or null for a node without them (DS-1335)
void SceneDescription::words(const drift::core::scene::Node& n, drift::core::emit::ISink& out_sink) const {
  out_sink.value(drift::core::scene::Vocabulary::word(words_->role(n))).beginList();
  for (const auto& t : n.tags) out_sink.value(t.value.empty() ? t.name : t.name + " " + t.value);
  out_sink.endList();
  if (!n.member) {
    out_sink.null();
    return;
  }
  const auto& m = *n.member;
  out_sink.beginList().value(m.name);
  if (m.params)
    texts(*m.params, out_sink);
  else
    out_sink.null();
  out_sink.value(m.type).value(m.multiplicity).value(m.defaultValue).value(m.detail).endList();
}

// the reader's page as its tool declares it, the keys of its records in byte order (REQ-01826-1)
void SceneDescription::view(const drift::core::scene::SceneView& v, drift::core::emit::ISink& out_sink) {
  static const char* const of[] = {"contents", "ports", "relations", "artefacts", "contracts", "proofs", "rules", "diagrams", "tours", "findings", "coverage", "conversation"};
  static const char* const keeps[] = {"all", "unproved", "unlinked", "draft"};
  static const char* const draws[] = {"boxes", "calls", "rules"};
  const auto lists = [&out_sink](const char* name, const std::vector<drift::core::scene::ViewList>& all) {
    out_sink.field(name).beginList();
    for (const auto& l : all) {
      out_sink.beginList().value(l.name).value(l.title).value(l.color).value(of[static_cast<int>(l.of)]);
      texts(l.kinds, out_sink);
      out_sink.value(l.note).value(l.folded).value(l.opens).beginList();
      for (const auto& f : l.filters) out_sink.beginList().value(f.title).value(keeps[static_cast<int>(f.keep)]).endList();
      out_sink.endList().boolean(l.lines).boolean(l.sought).value(l.accent).endList();
    }
    out_sink.endList();
  };
  const auto buttons = [&out_sink](const char* name, const std::vector<drift::core::scene::ViewPerspective>& all) {
    out_sink.field(name).beginList();
    for (const auto& p : all)
      out_sink.beginList().value(p.name).value(p.title).value(p.help).value(draws[static_cast<int>(p.draws)]).value(p.opens).endList();
    out_sink.endList();
  };
  out_sink.field("view").beginRecord();
  buttons("buttons", v.buttons);
  lists("card", v.card);
  lists("counts", v.counts);
  out_sink.field("large").integer(v.large).field("links").boolean(v.links);
  lists("panels", v.panels);
  buttons("perspectives", v.perspectives);
  out_sink.field("relations");
  texts(v.relations, out_sink);
  out_sink.field("tool").value(v.tool).field("words").beginRecord();
  for (const auto& [place, word] : v.words) out_sink.field(place).value(word);  // a std::map: in byte order
  out_sink.endRecord().endRecord();
}

std::string SceneDescription::name() const { return "scene"; }

std::vector<drift::core::scene::StyleProblem> SceneDescription::warnings() const {
  if (!sheet_) return {};
  std::vector<drift::core::scene::StyleProblem> out = sheet_->problems();
  for (int r : looks_.unmatched) {
    const auto& rule = sheet_->rules()[r];
    out.push_back({rule.file, rule.line, "the rule \"" + rule.selector + "\" matches nothing"});
  }
  return out;
}

void SceneDescription::looks(drift::core::emit::ISink& out_sink) const {
  using drift::core::scene::StyleSheet;
  out_sink.field("looks").beginRecord().field("artefacts").beginRecord();
  for (const auto& [kind, set] : looks_.artefacts) out_sink.field(kind).integer(set);
  out_sink.endRecord().field("kinds").beginRecord();
  for (const auto& [kind, set] : looks_.kinds) out_sink.field(kind).integer(set);
  out_sink.endRecord().field("problems").beginList();
  for (const auto& p : sheet_->problems()) out_sink.beginList().value(p.file).integer(p.line).value(p.message).endList();
  out_sink.endList().field("rules").beginList();
  for (const auto& r : sheet_->rules())
    out_sink.beginList().value(StyleSheet::word(r.layer)).value(r.file).integer(r.line).value(r.selector).endList();
  out_sink.endList().field("sets").beginList();
  for (const auto& set : looks_.sets) {
    out_sink.beginList();
    for (const auto& v : set) out_sink.beginList().value(v.property).value(v.value).integer(v.rule).integer(v.inherited).endList();
    out_sink.endList();
  }
  out_sink.endList().field("sources").beginList();
  for (const auto& s : sources_)
    out_sink.beginList().value(StyleSheet::word(s.layer)).value(s.file).integer(s.line).value(s.text).endList();
  out_sink.endList().field("unmatched").beginList();
  for (int r : looks_.unmatched) out_sink.integer(r);
  out_sink.endList().endRecord();
}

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
  // each kind's category (DS-427), its kinds in byte order as a record's fields are; from the kinds declared when the
  // scene declares any, so a category is a fact of a word (DS-1335)
  std::vector<std::pair<std::string, std::string>> categories = doc.categories;
  if (words_) {
    categories.clear();
    for (const auto& k : doc.kinds)
      if (!k.category.empty()) categories.emplace_back(k.name, k.category);
    std::sort(categories.begin(), categories.end());
    categories.erase(std::unique(categories.begin(), categories.end()), categories.end());  // a word declared twice the same way
  }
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
  // the tag words the reader filters by, only in a scene whose tool declares one: any other is written as it was (DS-1377)
  using drift::core::scene::TagFilter;
  const bool filters = std::any_of(doc.tags.begin(), doc.tags.end(), [](const auto& t) { return t.filter != TagFilter::None; });
  if (filters) {
    out_sink.field("filter");
    texts({"word", "title", "mark"}, out_sink);
  }
  out_sink.field("link");
  // a scene that declares its words appends each link's role and each node's role, tags and parts (DS-1335)
  std::vector<std::string> linkFields = {"from", "to", "kind", "count", "multiplicity", "behaviours"};
  if (words_) linkFields.push_back("role");
  if (sheet_) linkFields.push_back("look");  // each link's look, by its index in looks.sets (DS-1336)
  texts(linkFields, out_sink);
  if (doc.view) {  // the reader's page as the tool declares it (REQ-01826-1): its lists' columns
    out_sink.field("list");
    texts({"name", "title", "color", "of", "kinds", "note", "folded", "opens", "filters", "lines", "sought", "accent"}, out_sink);
  }
  out_sink.field("node");
  // language is the last column: appended, so a reader that decodes by the names of the fields reads it or ignores
  // it, and the scene stays version 2 (DS-1264)
  // each node's measures come after it, for the browser's placer to place it again (DS-1349); a scene that declares its
  // words appends each node's role, tags and parts (DS-1335)
  std::vector<std::string> nodeFields = {"id", "kind", "parent", "label", "stereotype", "visibility", "requirements", "full", "lean", "language", "measures"};
  if (words_) nodeFields.insert(nodeFields.end(), {"role", "tags", "member"});
  if (sheet_) nodeFields.push_back("look");  // each node's look, by its index in looks.sets (DS-1336)
  const bool inherits = std::any_of(doc.nodes.begin(), doc.nodes.end(), [](const auto& n) { return !n.from.empty(); });
  if (inherits) nodeFields.push_back("from");  // the box a row is inherited from, only in a scene with one (DS-1377)
  texts(nodeFields, out_sink);
  if (doc.view) {
    out_sink.field("perspective");
    texts({"name", "title", "help", "draws", "opens"}, out_sink);
  }
  out_sink.field("requirement");
  texts({"id", "kind", "title", "status", "text", "parent", "scope", "nodes", "signature", "outcomes", "binds"}, out_sink);
  out_sink.field("rule");
  // the rules of each box, only in a scene whose tool says which apply to it: any other is written as it was (DS-1375)
  const bool reaches = std::any_of(doc.rules.begin(), doc.rules.end(), [](const auto& r) { return !r.applies.empty(); });
  std::vector<std::string> ruleFields = {"id", "kind", "name", "title", "scope", "lines", "requirements", "breaches", "file", "line", "covers"};
  if (reaches) ruleFields.insert(ruleFields.end(), {"level", "held", "applies"});
  // whether each was decided, only in a scene with a diagnostic or a rule that was not (DS-1379)
  const bool diagnoses = std::any_of(doc.rules.begin(), doc.rules.end(), [](const auto& r) { return r.kind == "diagnostic" || !r.decided; });
  if (diagnoses) ruleFields.push_back("decided");
  // what the tool says of one while nothing breaks it, only in a scene where it says so of any (REQ-01826-1)
  const bool states = std::any_of(doc.rules.begin(), doc.rules.end(), [](const auto& r) { return !r.state.empty(); });
  if (states) ruleFields.push_back("state");
  texts(ruleFields, out_sink);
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
  out_sink.endRecord();
  if (filters) {
    out_sink.field("filters").beginList();
    for (const auto& t : doc.tags)
      if (t.filter != TagFilter::None) out_sink.beginList().value(t.name).value(t.title).boolean(t.filter == TagFilter::Mark).endList();
    out_sink.endList();
  }
  out_sink.field("lean_world");
  box(lean_.world, out_sink);
  out_sink.field("links").beginList();
  for (const auto& l : doc.links) {
    out_sink.beginList().integer(node(l.from)).integer(node(l.to)).value(l.kind).integer(l.count).value(l.multiplicity).beginList();
    for (const auto& s : l.sequences) {  // a sequence id, X::sequence or X::sequence/scenario, as the behaviour it is
      const int b = behaviourOf(s);
      if (b >= 0) out_sink.integer(b);
    }
    out_sink.endList();
    if (words_) out_sink.value(drift::core::scene::Vocabulary::role(l));
    if (sheet_) out_sink.integer(looks_.links[&l - doc.links.data()]);
    out_sink.endList();
  }
  out_sink.endList();
  if (sheet_) looks(out_sink);  // "looks" sorts between "links" and "nodes" (DS-1336)
  out_sink.field("nodes").beginList();
  for (size_t i = 0; i < doc.nodes.size(); ++i) {
    const auto& n = doc.nodes[i];
    out_sink.beginList().value(n.id).value(n.kind).integer(node(n.parent)).value(words_ ? words_->label(n) : n.label);
    out_sink.value(n.stereotype).value(n.visibility);
    texts(n.requirements, out_sink);
    if (sheet_ && !full_.shown[i])  // a node its scene's rules fold or hide has no box (DS-1336)
      out_sink.null();
    else
      box(full_.boxes[i], out_sink);
    if (lean_.shown[i])
      box(lean_.boxes[i], out_sink);
    else
      out_sink.null();
    out_sink.value(n.language);
    const auto& m = n.measures;
    out_sink.beginList().number(m.head).number(m.text).number(m.name).number(m.pad).endList();
    if (words_) words(n, out_sink);
    if (sheet_) out_sink.integer(looks_.nodes[i]);
    if (inherits) out_sink.integer(node(n.from));
    out_sink.endList();
  }
  out_sink.endList();
  placement(doc.placement, out_sink);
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
    out_sink.endList();
    if (reaches) {
      out_sink.value(r.level).boolean(r.held).beginList();
      for (const auto& a : r.applies)
        if (node(a.node) >= 0) out_sink.beginList().integer(node(a.node)).integer(node(a.from)).endList();
      out_sink.endList();
    }
    if (diagnoses) out_sink.boolean(r.decided);
    if (states) out_sink.value(r.state);
    out_sink.endList();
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
  if (doc.view) view(*doc.view, out_sink);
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
  box(full_.world, out_sink);
  out_sink.endRecord();
}

}  // namespace viewer
}  // namespace core
}  // namespace drift
