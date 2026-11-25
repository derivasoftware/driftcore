// driftcore step 4: DriftSpec as a child of the core (proof of concept).
//
// Loads each workspace with DriftSpec's own engine, translates its model into the core's graph with DriftSpec's
// kinds as children of the core's bases (BASE-KINDS.md), runs the core's rule engine over it, and compares what both
// say: the rule findings (code, where, message), the breaches of every rule, and every table. Prints one line per
// workspace and every difference. Exit 1 when anything differs.
//
// Built against DriftSpec's library and the core's kind, graph and rules sources only (tools/driftspec-rules/build.sh).

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "ds/api/Workspace.hpp"
#include "ds/check/Resolver.hpp"
#include "ds/graph/Formula.hpp"
#include "ds/graph/Graph.hpp"
#include "ds/kind/KindTable.hpp"
#include "ds/model/Metamodel.hpp"
#include "ds/model/Model.hpp"
#include "ds/rules/Evaluator.hpp"

namespace {

// DriftSpec's kinds under the core's bases (BASE-KINDS.md)
const std::map<std::string, std::string> kEntityBase = {
    {"package", "container"},  {"module", "container"},    {"class", "classifier"},   {"interface", "classifier"},
    {"enum", "classifier"},    {"attribute", "property"},  {"method", "operation"},   {"operator", "operation"},
    {"operation", "operation"}, {"function", "operation"}, {"requirement", "artefact"}, {"constraint", "artefact"},
    {"verification", "artefact"}, {"sequence", "behaviour"}, {"usecase", "behaviour"}, {"state", "behaviour"},
    {"message", "step"},       {"frame", "step"},          {"outcome", "step"},       {"step", "step"},
    {"rule", "logic"},         {"definition", "logic"},    {"diagram", "view"},       {"view", "view"},
};
const std::set<std::string> kTraces = {"refines", "verifies", "satisfies", "constrained-by"};

std::string childName(const std::string& name) { return name; }

// DriftSpec's domain number (BASE-KINDS.md registry)
constexpr ds::kind::DomainId kDriftSpec = 1;

class DriftSpecNames : public ds::rules::INames {
 public:
  explicit DriftSpecNames(const ds::check::Resolver& resolver) : resolver_(resolver) {}
  std::string resolve(const std::string& name, const std::string& scope) const override { return resolver_.resolve(name, scope); }

 private:
  const ds::check::Resolver& resolver_;
};

ds::graph::Location at(const ds::model::Location& l) { return {l.file, l.line, l.column, l.endLine}; }

ds::graph::Term term(const ds::model::Term& t) { return {t.text, t.variable, t.value, t.field, t.property}; }

ds::graph::Literal literal(const ds::model::Literal& l) {
  ds::graph::Literal out;
  out.form = static_cast<ds::graph::LiteralForm>(static_cast<int>(l.form));
  out.negated = l.negated;
  out.name = l.name;
  for (const auto& t : l.terms) out.terms.push_back(term(t));
  out.location = at(l.location);
  return out;
}

std::vector<ds::graph::Literal> body(const std::vector<ds::model::Literal>& b) {
  std::vector<ds::graph::Literal> out;
  for (const auto& l : b) out.push_back(literal(l));
  return out;
}

std::string line(const std::string& code, const std::string& file, int lineNo, const std::string& message) {
  return code + " " + std::filesystem::path(file).filename().string() + ":" + std::to_string(lineNo) + " " + message;
}

int compare(const std::string& root, std::ostream& out) {
  ds::api::Files files;
  for (const auto& e : std::filesystem::recursive_directory_iterator(root))
    if (e.is_regular_file() && e.path().extension() == ".ds") {
      std::ifstream in(e.path(), std::ios::binary);
      std::ostringstream text;
      text << in.rdbuf();
      files[std::filesystem::relative(e.path(), root).string()] = text.str();
    }
  static const ds::model::Metamodel metamodel;
  const ds::api::Workspace ws = ds::api::Workspace::madeFor(metamodel, files);
  const ds::model::Model& model = ws.model();

  // the tables: the core's bases, DriftSpec's kinds and relations as their children
  ds::kind::KindTable kinds = ds::kind::KindTable::entities();
  ds::kind::KindTable relationKinds = ds::kind::KindTable::relations();
  std::map<int, ds::kind::KindId> kindOf;            // DriftSpec's Kind -> the core's id
  std::map<ds::kind::KindId, ds::model::Kind> back;  // and back, for joins
  static std::set<std::string> collided;            // DriftSpec's kinds named as a base
  for (const auto& spec : metamodel.kinds()) {
    const std::string& name = metamodel.nameOf(spec.kind);
    const auto base = kEntityBase.find(name);
    // a kind named as a base (DriftSpec's operation, step, view) is taken as that base: a collision BASE-KINDS.md forbids,
    // reported by the tool and left to decide; no rule of DriftSpec's workspaces ranges over the three
    const auto same = kinds.idOf(name);
    if (same && !collided.count(name)) collided.insert(name);
    const ds::kind::KindId id =
        same ? *same
             : kinds.add(ds::kind::kindId(kDriftSpec, static_cast<std::uint16_t>(spec.kind)), childName(name),
                         base == kEntityBase.end() ? "entity" : base->second);
    kindOf[static_cast<int>(spec.kind)] = id;
    back[id] = spec.kind;
  }
  // DriftSpec's relations take their place in its metamodel's table; one it relates but does not declare, a place
  // after them
  std::uint16_t nextRelation = 0;
  const auto relationId = [&](const std::string& name) {
    if (const auto known = relationKinds.idOf(name)) return *known;
    return relationKinds.add(ds::kind::kindId(kDriftSpec, nextRelation++), name, kTraces.count(name) ? "traces" : "depends");
  };
  for (const auto& spec : metamodel.relations()) relationId(spec.kind);
  nextRelation = 1000;

  ds::graph::Graph graph(kinds, relationKinds);
  for (const auto& p : model.entities()) {
    const ds::model::Entity& e = p.second;
    ds::graph::Entity g;
    g.kind = kindOf.at(static_cast<int>(e.kind));
    g.id = e.id;
    g.name = e.name;
    g.scope = e.scope;
    g.fields = e.fields;
    g.flags = e.flags;
    g.location = at(e.location);
    g.expected = e.expected;
    graph.declare(g);
  }
  for (const auto& r : model.index().all()) graph.relate({relationId(r.kind), r.from, r.to, at(r.location)});

  std::map<std::string, ds::graph::Formula> formulas;
  for (const auto& p : model.formulas()) {
    const ds::model::Formula& f = p.second;
    ds::graph::Formula g;
    const ds::model::Entity* owner = model.find(p.first);
    g.role = !owner ? ds::graph::Role::Rule
             : owner->kind == ds::model::Kind::Definition ? ds::graph::Role::Definition
             : owner->kind == ds::model::Kind::Diagram    ? ds::graph::Role::Table
                                                          : ds::graph::Role::Rule;
    for (const auto& r : f.ranges) g.ranges.push_back({r.kind, r.variable, r.scope, at(r.location)});
    g.where = body(f.where);
    for (const auto& c : f.claims) g.claims.push_back(body(c));
    g.never = f.never;
    g.parameters = f.parameters;
    for (const auto& c : f.cases) g.cases.push_back(body(c));
    for (const auto& c : f.columns) g.columns.push_back({c.name, c.form, c.variable, c.field, c.property, body(c.body), at(c.location)});
    formulas[p.first] = g;
  }

  const ds::check::Resolver resolver(model);
  const DriftSpecNames names(resolver);
  ds::rules::Domain domain{graph, formulas, names};
  domain.argsTo = [&](const std::string& call) {
    std::vector<std::pair<std::string, std::string>> args;
    const ds::model::Entity* message = model.find(call);
    if (!message) return args;
    for (const auto& r : model.index().all())
      if (r.kind == "calls" && r.from == call)
        if (const ds::model::Entity* op = model.find(r.to)) {
          for (std::size_t i = 0; i < op->params.size() && i < message->args.size(); ++i) args.push_back({op->params[i].name, message->args[i]});
          break;
        }
    return args;
  };
  domain.joins = [&](const std::string& relation, ds::kind::KindId kind, bool from) {
    const ds::model::RelationSpec* spec = metamodel.relationOf(relation);
    const auto k = back.find(kind);
    if (!spec || k == back.end()) return true;
    const auto& ends = from ? spec->from : spec->to;
    return ends.empty() || std::find(ends.begin(), ends.end(), k->second) != ends.end();
  };

  domain.boxOf = [](std::string box) {
    while (!box.empty() && (box.back() == '@' || box.back() == ':')) box.pop_back();
    return box;
  };
  ds::rules::Evaluator evaluator(domain);
  const std::vector<ds::graph::Finding> found = evaluator.run();

  // what each says
  static const std::set<std::string> kRuleCodes = {"E-RULE-UNKNOWN", "E-RULE-ARITY",   "E-RULE-UNSAFE",
                                                   "E-RULE-UNSTRATIFIED", "E-RULE-PATTERN", "E-RULE-BROKEN",
                                                   "W-RULE-NEVER-MATCHES"};
  std::multiset<std::string> theirs, ours;
  for (const auto* list : {&model.findings(), &model.coverage()})
    for (const auto& f : *list)
      if (kRuleCodes.count(f.code)) theirs.insert(line(f.code, f.location.file, f.location.line, f.message));
  for (const auto& f : found) ours.insert(line(f.code, f.location.file, f.location.line, f.message));
  std::size_t breaches = 0, breachesSame = 0;
  for (const auto& p : model.breaches()) {
    const auto it = evaluator.breaches().find(p.first);
    for (std::size_t i = 0; i < p.second.size(); ++i) {
      ++breaches;
      if (it != evaluator.breaches().end() && i < it->second.size() && it->second[i].bindings == p.second[i].bindings &&
          it->second[i].witness == p.second[i].witness)
        ++breachesSame;
    }
  }
  std::size_t coreBreaches = 0;
  for (const auto& p : evaluator.breaches()) coreBreaches += p.second.size();
  std::size_t tablesSame = 0;
  for (const auto& p : model.tables()) {
    const auto it = evaluator.tables().find(p.first);
    if (it != evaluator.tables().end() && it->second.columns == p.second.columns && it->second.rows == p.second.rows &&
        it->second.kinds == p.second.kinds)
      ++tablesSame;
  }
  const bool same = theirs == ours && breaches == breachesSame && breaches == coreBreaches && tablesSame == model.tables().size() &&
                    model.tables().size() == evaluator.tables().size();
  out << (same ? "same    " : "DIFFERS ") << root << ": " << model.formulas().size() << " formulas, " << theirs.size()
      << " rule findings, " << breaches << " breaches, " << model.tables().size() << " tables\n";
  if (!collided.empty()) {
    out << "  kinds named as a base, taken as the base:";
    for (const auto& c : collided) out << " " << c;
    out << "\n";
    collided.clear();
  }
  if (!same) {
    for (const auto& s : theirs)
      if (!ours.count(s)) out << "  only DriftSpec: " << s << "\n";
    for (const auto& s : ours)
      if (!theirs.count(s)) out << "  only core:      " << s << "\n";
    for (const auto& p : model.tables()) {
      const auto it = evaluator.tables().find(p.first);
      if (it == evaluator.tables().end()) { out << "  table " << p.first << ": core has none\n"; continue; }
      const auto& x = p.second;
      const auto& y = it->second;
      if (x.columns != y.columns) out << "  table " << p.first << ": columns differ\n";
      for (std::size_t r = 0; r < std::max(x.rows.size(), y.rows.size()); ++r) {
        const auto row = [](const ds::graph::Tabulated& t, std::size_t i, bool kinds) {
          std::string s;
          if (i < (kinds ? t.kinds.size() : t.rows.size()))
            for (const auto& c : (kinds ? t.kinds[i] : t.rows[i])) s += "[" + c + "]";
          return s;
        };
        ds::graph::Tabulated xt{x.columns, x.rows, x.kinds};
        if (row(xt, r, false) != row(y, r, false) || row(xt, r, true) != row(y, r, true))
          out << "  table " << p.first << " row " << r << ":\n    DriftSpec " << row(xt, r, false) << " " << row(xt, r, true) << "\n    core      "
              << row(y, r, false) << " " << row(y, r, true) << "\n";
      }
    }
    out << "  breaches " << breaches << " DriftSpec, " << coreBreaches << " core, " << breachesSame << " the same; tables " << tablesSame
        << " of " << model.tables().size() << " the same (core " << evaluator.tables().size() << ")\n";
  }
  return same ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
  int status = 0;
  for (int i = 1; i < argc; ++i) status |= compare(argv[i], std::cout);
  return status;
}
