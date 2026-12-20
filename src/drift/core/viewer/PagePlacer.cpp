#include "drift/core/viewer/PagePlacer.hpp"

#include <set>
#include <utility>

#include <nlohmann/json.hpp>

namespace drift {
namespace core {
namespace viewer {

namespace {

using Json = nlohmann::json;

// Every read below checks the type before it takes the value: nlohmann would throw on a wrong one, and the browser's
// build has no exceptions, so a wrong type would abort it (DS-1349). The reads are lambdas of the class's file: what it
// does is the class's, tested through it.
const auto member = [](const Json& j, const char* key) -> const Json* {
  if (!j.is_object()) return nullptr;
  const auto at = j.find(key);
  return at == j.end() ? nullptr : &*at;
};

const auto number = [](const Json& j, const char* key, double otherwise) -> double {
  const Json* v = member(j, key);
  return v && v->is_number() ? v->get<double>() : otherwise;
};

const auto flag = [](const Json& j, const char* key, bool otherwise) -> bool {
  const Json* v = member(j, key);
  return v && v->is_boolean() ? v->get<bool>() : otherwise;
};

const auto text = [](const Json& j) -> std::string { return j.is_string() ? j.get<std::string>() : std::string(); };

// the column of each name in a record's fields, -1 for a name it lacks
const auto columns = [](const Json& fields) -> std::map<std::string, int> {
  std::map<std::string, int> at;
  if (!fields.is_array()) return at;
  for (std::size_t i = 0; i < fields.size(); ++i)
    if (fields[i].is_string()) at[fields[i].get<std::string>()] = static_cast<int>(i);
  return at;
};

const auto cell = [](const Json& record, const std::map<std::string, int>& at, const char* name) -> const Json* {
  const auto c = at.find(name);
  if (c == at.end() || !record.is_array() || c->second >= static_cast<int>(record.size())) return nullptr;
  return &record[static_cast<std::size_t>(c->second)];
};

const auto index = [](const Json* v) -> int { return v && v->is_number_integer() ? v->get<int>() : -1; };

const auto leaf = [](const Json& p, const char* key, drift::core::scene::LeafMeasures& m) {
  const Json* j = member(p, key);
  if (!j) return;
  m.head = number(*j, "head", m.head), m.step = number(*j, "step", m.step), m.rowH = number(*j, "rowH", m.rowH);
  m.inset = number(*j, "inset", m.inset), m.pad = number(*j, "pad", m.pad), m.minW = number(*j, "minW", m.minW);
  m.maxW = number(*j, "maxW", m.maxW), m.minH = number(*j, "minH", m.minH), m.fixedW = number(*j, "fixedW", m.fixedW);
};

const auto container = [](const Json& p, const char* key, drift::core::scene::ContainerMeasures& m) {
  const Json* j = member(p, key);
  if (!j) return;
  m.left = number(*j, "left", m.left), m.top = number(*j, "top", m.top), m.right = number(*j, "right", m.right);
  m.bottom = number(*j, "bottom", m.bottom), m.gap = number(*j, "gap", m.gap), m.factor = number(*j, "factor", m.factor);
  m.atLeast = number(*j, "atLeast", m.atLeast), m.portLeft = number(*j, "portLeft", m.portLeft);
  m.portTop = number(*j, "portTop", m.portTop), m.portGap = number(*j, "portGap", m.portGap);
};

const auto profileOf = [](const Json& p) -> drift::core::scene::PlacementProfile {
  drift::core::scene::PlacementProfile out;
  leaf(p, "unit", out.unit);
  leaf(p, "iface", out.iface);
  container(p, "root", out.root);
  container(p, "package", out.package);
  container(p, "module", out.module);
  container(p, "room", out.room);
  out.treeDrop = number(p, "treeDrop", out.treeDrop);
  out.treeGap = number(p, "treeGap", out.treeGap);
  if (const Json* kinds = member(p, "inherits"); kinds && kinds->is_array()) {
    out.inherits.clear();
    for (const Json& k : *kinds)
      if (k.is_string()) out.inherits.push_back(k.get<std::string>());
  }
  out.sortByHeight = flag(p, "sortByHeight", out.sortByHeight);
  out.trees = flag(p, "trees", out.trees);
  out.treesFirst = flag(p, "treesFirst", out.treesFirst);
  out.ports = flag(p, "ports", out.ports);
  out.ifacesFirst = flag(p, "ifacesFirst", out.ifacesFirst);
  out.inheritOrder = flag(p, "inheritOrder", out.inheritOrder);
  out.roomForModules = flag(p, "roomForModules", out.roomForModules);
  return out;
};

}  // namespace

PagePlacer::PagePlacer(std::string_view scene) {
  if (!read(scene)) return;
  placer_ = std::make_unique<drift::core::scene::Placer>(document_, *document_.placement);
  widths_ = placer_->place({}).widths;
  place("{}");
}

bool PagePlacer::read(std::string_view scene) {
  const Json j = Json::parse(scene.begin(), scene.end(), nullptr, false);
  if (j.is_discarded() || !j.is_object()) {
    error_ = "the scene is not a JSON object";
    return false;
  }
  const Json* fields = member(j, "fields");
  const Json* nodes = member(j, "nodes");
  const Json* placement = member(j, "placement");
  if (!fields || !nodes || !nodes->is_array()) {
    error_ = "the scene has no nodes";
    return false;
  }
  if (!placement || !placement->is_object()) {
    error_ = "the scene carries no placement";
    return false;
  }
  const Json* nodeFields = member(*fields, "node");
  const auto node = columns(nodeFields ? *nodeFields : Json());
  document_.nodes.resize(nodes->size());
  std::vector<int> parents(nodes->size(), -1);
  for (std::size_t i = 0; i < nodes->size(); ++i) {
    const Json& r = (*nodes)[i];
    drift::core::scene::Node& n = document_.nodes[i];
    if (const Json* v = cell(r, node, "id")) n.id = text(*v);
    if (const Json* v = cell(r, node, "kind")) n.kind = text(*v);
    if (const Json* v = cell(r, node, "visibility")) n.visibility = text(*v);
    parents[i] = index(cell(r, node, "parent"));
    const Json* m = cell(r, node, "measures");
    if (m && m->is_array() && m->size() == 4 && (*m)[0].is_number() && (*m)[1].is_number() && (*m)[2].is_number() &&
        (*m)[3].is_number()) {
      n.measures.head = (*m)[0].get<double>(), n.measures.text = (*m)[1].get<double>();
      n.measures.name = (*m)[2].get<double>(), n.measures.pad = (*m)[3].get<double>();
    }
  }
  const int count = static_cast<int>(nodes->size());
  for (int i = 0; i < count; ++i)
    if (parents[i] >= 0 && parents[i] < count) document_.nodes[i].parent = document_.nodes[parents[i]].id;
  const Json* links = member(j, "links");
  const Json* linkFields = member(*fields, "link");
  const auto link = columns(linkFields ? *linkFields : Json());
  if (links && links->is_array())
    for (const Json& r : *links) {
      const int from = index(cell(r, link, "from")), to = index(cell(r, link, "to"));
      const Json* kind = cell(r, link, "kind");
      if (from < 0 || to < 0 || from >= count || to >= count || !kind) continue;
      drift::core::scene::Link l;
      l.from = document_.nodes[from].id;
      l.to = document_.nodes[to].id;
      l.kind = text(*kind);
      document_.links.push_back(std::move(l));
    }
  document_.placement = profileOf(*placement);
  return true;
}

bool PagePlacer::ready() const { return placer_ != nullptr; }

const std::string& PagePlacer::error() const { return error_; }

int PagePlacer::nodes() const { return static_cast<int>(document_.nodes.size()); }

bool PagePlacer::place(std::string_view ask) {
  if (!placer_) return false;
  const Json j = Json::parse(ask.begin(), ask.end(), nullptr, false);
  if (j.is_discarded() || !j.is_object()) {
    error_ = "the ask is not a JSON object";
    return false;
  }
  std::vector<drift::core::scene::SizeRule> rules;
  if (const Json* rs = member(j, "rules")) {
    if (!rs->is_array()) {
      error_ = "the rules are not a list";
      return false;
    }
    for (const Json& r : *rs) {
      if (!r.is_array() || r.size() != 3 || !r[0].is_string() || !r[1].is_string() || !r[2].is_string()) {
        error_ = "a rule is not [selector, property, value]";
        return false;
      }
      rules.push_back({r[0].get<std::string>(), r[1].get<std::string>(), r[2].get<std::string>()});
    }
  }
  std::set<std::string> isolated;
  if (const Json* is = member(j, "isolated")) {
    if (!is->is_array()) {
      error_ = "the isolated are not a list";
      return false;
    }
    for (const Json& id : *is)
      if (id.is_string()) isolated.insert(id.get<std::string>());
  }
  const bool follow = flag(j, "follow", true);
  const drift::core::scene::PlacedScene placed = placer_->place(rules, follow ? &widths_ : nullptr, &isolated);
  result_.assign({placed.world.x, placed.world.y, placed.world.w, placed.world.h});
  result_.reserve(4 + 5 * placed.boxes.size());
  for (std::size_t i = 0; i < placed.boxes.size(); ++i) {
    const auto& b = placed.boxes[i];
    result_.insert(result_.end(), {placed.shown[i] ? 1.0 : 0.0, b.x, b.y, b.w, b.h});
  }
  error_.clear();
  return true;
}

const std::vector<double>& PagePlacer::result() const { return result_; }

}  // namespace viewer
}  // namespace core
}  // namespace drift
