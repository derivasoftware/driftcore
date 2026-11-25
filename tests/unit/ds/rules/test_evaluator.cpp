#include <gtest/gtest.h>

#include <map>
#include <string>
#include <vector>

#include "ds/graph/Formula.hpp"
#include "ds/graph/Graph.hpp"
#include "ds/kind/KindTable.hpp"
#include "ds/rules/Evaluator.hpp"

namespace {

using ds::graph::LiteralForm;
using ds::kind::KindId;

/// Names as written are identities: enough for a graph built by hand.
class Exact : public ds::rules::INames {
 public:
  explicit Exact(const ds::graph::Graph& graph) : graph_(graph) {}
  std::string resolve(const std::string& name, const std::string&) const override { return graph_.find(name) ? name : ""; }

 private:
  const ds::graph::Graph& graph_;
};

/// The evaluator alone, in the core (REQ-00096-1, driftcore): a domain whose kinds are children of the core's bases, a
/// graph built by hand, a formula stated on it, the rule decided. DriftSpec's own test, on a domain of its kinds.
class TestEvaluator : public ::testing::Test {
 protected:
  ds::kind::KindTable kinds = ds::kind::KindTable::entities();
  ds::kind::KindTable relationKinds = ds::kind::KindTable::relations();
  KindId package = kinds.add(ds::kind::kindId(1, 0), "package", "container");
  KindId module = kinds.add(ds::kind::kindId(1, 1), "module", "container");
  KindId cls = kinds.add(ds::kind::kindId(1, 2), "class", "classifier");
  KindId iface = kinds.add(ds::kind::kindId(1, 3), "interface", "classifier");
  KindId rule = kinds.add(ds::kind::kindId(1, 4), "rule", "logic");
  KindId inherits = relationKinds.add(ds::kind::kindId(1, 5), "inherits", "depends");
  KindId uses = relationKinds.add(ds::kind::kindId(1, 6), "uses", "depends");
  KindId contains = static_cast<KindId>(ds::kind::BaseRelation::Contains);
  ds::graph::Graph graph{kinds, relationKinds};
  std::map<std::string, ds::graph::Formula> formulas;

  void SetUp() override {
    declare(package, "p", "");
    declare(module, "p@m", "p");
    declare(cls, "p@m::A", "p@m");
    declare(cls, "p@m::B", "p@m");
    declare(rule, "p@m::r", "p@m");
    graph.relate({inherits, "p@m::A", "p@m::B", {}});
  }

  void declare(KindId kind, const std::string& id, const std::string& scope) {
    graph.declare({kind, id, id, scope});
    if (!scope.empty()) graph.relate({contains, scope, id, {}});
  }

  static ds::graph::Literal literal(LiteralForm form, const std::string& name, std::vector<ds::graph::Term> terms) {
    ds::graph::Literal l;
    l.form = form;
    l.name = name;
    l.terms = std::move(terms);
    return l;
  }

  std::vector<std::string> broken() {
    const Exact names(graph);
    const ds::rules::Domain domain{graph, formulas, names};
    std::vector<std::string> out;
    for (const auto& f : ds::rules::Evaluator(domain).run())
      if (f.code == "E-RULE-BROKEN") out.push_back(f.message);
    return out;
  }
};

TEST_F(TestEvaluator, ANeverIsBrokenByEachBindingWithAnAnswer) {
  ds::graph::Formula f;
  f.ranges.push_back({"class", "c", "p@m", {}});
  f.never = true;
  f.claims.push_back({literal(LiteralForm::Relation, "inherits", {{"c", true}, {"x", true}})});
  formulas["p@m::r"] = f;
  EXPECT_EQ(broken(), (std::vector<std::string>{"p@m::r is broken for c = p@m::A: x = p@m::B"}));
}

// Regression (DS-127): a containment cycle ends the walks instead of looping for ever.
TEST_F(TestEvaluator, AContainmentCycleEndsTheWalksInsteadOfLoopingForEver) {
  graph.relate({contains, "p@m::A", "p@m", {}});
  ds::graph::Formula f;
  f.ranges.push_back({"class", "c", "p@m", {}});
  f.never = true;
  f.claims.push_back({literal(LiteralForm::In, "", {{"x", true}, {"c", true}}), literal(LiteralForm::In, "", {{"c", true}, {"y", true}})});
  formulas["p@m::r"] = f;
  (void)broken();
  SUCCEED();
}

TEST_F(TestEvaluator, AHoldsIsBrokenByEachBindingWithNoAnswer) {
  ds::graph::Formula f;
  f.ranges.push_back({"class", "c", "p@m", {}});
  f.claims.push_back({literal(LiteralForm::In, "", {{"c", true}, {"p", false}})});
  formulas["p@m::r"] = f;
  EXPECT_TRUE(broken().empty());
}

/// A range over a base takes every kind below it: `for c: classifier` binds the classes and the interface.
TEST_F(TestEvaluator, ARangeOverABaseTakesEveryKindBelowIt) {
  declare(iface, "p@m::I", "p@m");
  graph.relate({uses, "p@m::I", "p@m::A", {}});
  ds::graph::Formula f;
  f.ranges.push_back({"classifier", "c", "", {}});
  f.never = true;
  f.claims.push_back({literal(LiteralForm::Relation, "inherits", {{"c", true}, {"x", true}})});
  formulas["p@m::r"] = f;
  EXPECT_EQ(broken().size(), 1u);  // A inherits B; B and I inherit nothing
  f.claims = {{literal(LiteralForm::Relation, "depends", {{"c", true}, {"x", true}})}};
  formulas["p@m::r"] = f;
  // a literal of a base relation holds for every relation below it: A inherits B, I uses A
  EXPECT_EQ(broken(), (std::vector<std::string>{"p@m::r is broken for c = p@m::A: x = p@m::B",
                                                "p@m::r is broken for c = p@m::I: x = p@m::A"}));
}

/// A kind or a relation the tables do not hold is unknown, whatever domain wrote the formula.
TEST_F(TestEvaluator, AKindOrRelationTheTablesDoNotHoldIsUnknown) {
  ds::graph::Formula f;
  f.ranges.push_back({"widget", "c", "", {}});
  f.claims.push_back({literal(LiteralForm::Relation, "frobs", {{"c", true}, {"x", true}})});
  formulas["p@m::r"] = f;
  const Exact names(graph);
  const ds::rules::Domain domain{graph, formulas, names};
  std::vector<std::string> codes;
  for (const auto& found : ds::rules::Evaluator(domain).run()) codes.push_back(found.code);
  EXPECT_EQ(codes, (std::vector<std::string>{"E-RULE-UNKNOWN", "E-RULE-UNKNOWN"}));
}

}  // namespace
