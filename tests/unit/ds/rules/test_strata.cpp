#include <gtest/gtest.h>

#include <set>
#include <string>
#include <utility>
#include <vector>

#include <map>

#include "ds/graph/Formula.hpp"
#include "ds/graph/Graph.hpp"
#include "ds/kind/KindTable.hpp"
#include "ds/rules/Facts.hpp"
#include "ds/rules/Strata.hpp"

namespace {

using ds::graph::LiteralForm;
using ds::kind::KindId;

/// Names as written are identities.
class Exact : public ds::rules::INames {
 public:
  std::string resolve(const std::string& name, const std::string&) const override { return name; }
};

/// The order the definitions are computed in (DS-380), in the core (driftcore): above what they negate, after what they
/// apply.
class TestStrata : public ::testing::Test {
 protected:
  ds::kind::KindTable kinds = ds::kind::KindTable::entities();
  ds::kind::KindTable relationKinds = ds::kind::KindTable::relations();
  KindId package = kinds.add(ds::kind::kindId(1, 0), "package", "container");
  KindId module = kinds.add(ds::kind::kindId(1, 1), "module", "container");
  KindId cls = kinds.add(ds::kind::kindId(1, 2), "class", "classifier");
  KindId rule = kinds.add(ds::kind::kindId(1, 3), "rule", "logic");
  KindId definition = kinds.add(ds::kind::kindId(1, 4), "definition", "logic");
  KindId inherits = relationKinds.add(ds::kind::kindId(1, 5), "inherits", "depends");
  ds::graph::Graph model{kinds, relationKinds};
  std::map<std::string, ds::graph::Formula> formulas;
  std::map<std::string, std::vector<ds::graph::Breach>> breaches;
  Exact names;
  ds::rules::Domain domain{model, formulas, names};

  void SetUp() override {
    declare(package, "p", "");
    declare(module, "p@m", "p");
    declare(cls, "p@m::A", "p@m");
    declare(cls, "p@m::B", "p@m");
    declare(rule, "p@m::r", "p@m");
    declare(definition, "p@m::d", "p@m");
    model.relate({inherits, "p@m::A", "p@m::B", {}});
  }

  void declare(KindId kind, const std::string& id, const std::string& scope) {
    ds::graph::Entity e;
    e.kind = kind;
    e.id = id;
    e.name = id.substr(id.find_last_of(":@") + 1);
    e.scope = scope;
    model.declare(e);
    if (!scope.empty()) model.relate({static_cast<KindId>(ds::kind::BaseRelation::Contains), scope, id, {}});
  }

  static ds::graph::Literal literal(LiteralForm form, const std::string& name, std::vector<ds::graph::Term> terms, bool negated = false) {
    ds::graph::Literal l;
    l.form = form;
    l.name = name;
    l.terms = std::move(terms);
    l.negated = negated;
    return l;
  }

  /// A definition `d(x)` whose one case applies `e(x)`, negated when asked.
  void applies(const std::string& d, const std::string& e, bool negated) {
    ds::graph::Formula f;
    f.role = ds::graph::Role::Definition;
    f.parameters = {"x"};
    f.cases.push_back({literal(LiteralForm::Kind, "class", {{"x", true}}), literal(LiteralForm::Call, e, {{"x", true}}, negated)});
    formulas["p@m::" + d] = f;
  }
};

TEST_F(TestStrata, ADefinitionSitsAboveWhatItNegatesAndAfterWhatItApplies) {
  declare(definition, "p@m::e", "p@m");
  declare(definition, "p@m::g", "p@m");
  applies("d", "e", true);  // d negates e: one stratum above it
  applies("g", "e", false);
  ds::graph::Formula base;
  base.role = ds::graph::Role::Definition;
  base.parameters = {"x"};
  base.cases.push_back({literal(LiteralForm::Kind, "class", {{"x", true}})});
  formulas["p@m::e"] = base;
  ds::rules::Facts facts(domain, breaches);
  facts.record("p@m::d", "call:e", "p@m::e");
  facts.record("p@m::g", "call:e", "p@m::e");
  ds::rules::Strata strata(facts);
  std::set<std::string> invalid;
  EXPECT_TRUE(strata.stratify(invalid).empty());
  const auto levels = strata.levels(invalid);
  ASSERT_EQ(levels.size(), 2u);
  EXPECT_EQ(levels.at(0), (std::vector<std::string>{"p@m::e", "p@m::g"}));
  EXPECT_EQ(levels.at(1), (std::vector<std::string>{"p@m::d"}));
  EXPECT_EQ(strata.dependencyOrder({"p@m::g", "p@m::e"}), (std::vector<std::string>{"p@m::e", "p@m::g"}));
}

TEST_F(TestStrata, ANegationThroughRecursionHasNoStratum) {
  applies("d", "d", true);  // d holds where d does not
  ds::rules::Facts facts(domain, breaches);
  facts.record("p@m::d", "call:d", "p@m::d");
  ds::rules::Strata strata(facts);
  std::set<std::string> invalid;
  EXPECT_EQ(strata.stratify(invalid), (std::vector<std::string>{"p@m::d"}));
  EXPECT_TRUE(invalid.count("p@m::d"));
  EXPECT_TRUE(strata.levels(invalid).empty() || !strata.levels(invalid).begin()->second.empty());
}

}  // namespace
