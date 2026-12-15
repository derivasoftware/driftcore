#include <gtest/gtest.h>

#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/rules/Formula.hpp"
#include "drift/core/rules/FormulaOf.hpp"
#include "drift/core/rules/Literal.hpp"
#include "drift/core/rules/LiteralForm.hpp"
#include "drift/core/rules/Strata.hpp"
#include "drift/core/rules/Term.hpp"
#include "drift/core/rules/TermKind.hpp"
#include "rules/MapFacts.hpp"

namespace {

using drift::core::rules::Formula;
using drift::core::rules::FormulaOf;
using drift::core::rules::Literal;
using drift::core::rules::LiteralForm;
using drift::core::rules::TermKind;
using drift::core::test::MapFacts;
using Strata = drift::core::rules::Strata<MapFacts>;

/// The order the definitions are computed in (REQ-01662-1): above what they negate, after what they apply. A
/// definition is told by its formula's tag.
class TestStrata : public ::testing::Test {
 protected:
  MapFacts facts;
  std::map<std::string, Formula> formulas;

  void SetUp() override {
    facts.declare("class", "p@m::A");
    facts.declare("class", "p@m::B");
  }

  static Literal literal(LiteralForm form, const std::string& name, bool negated = false) {
    Literal l;
    l.form = form;
    l.name = name;
    l.terms = {{"x", TermKind::Variable, "", ""}};
    l.negated = negated;
    return l;
  }

  /// A definition `d(x)` whose one case applies `e(x)`, negated when asked; `e` "" for a case that applies none.
  void define(const std::string& d, const std::string& e, bool negated) {
    Formula f;
    f.of = FormulaOf::Definition;
    f.parameters = {"x"};
    f.cases.push_back({literal(LiteralForm::Kind, "class")});
    if (!e.empty()) {
      f.cases.back().push_back(literal(LiteralForm::Call, e, negated));
      facts.record("p@m::" + d, "call:" + e, "p@m::" + e);
    }
    formulas["p@m::" + d] = f;
  }
};

TEST_F(TestStrata, ADefinitionSitsAboveWhatItNegatesAndAfterWhatItApplies) {
  facts.index();
  define("d", "e", true);  // d negates e: one stratum above it
  define("g", "e", false);
  define("e", "", false);
  Formula rule;  // a rule writes no stratum of its own, whatever it applies
  rule.where.push_back(literal(LiteralForm::Call, "e"));
  formulas["p@m::r"] = rule;
  facts.record("p@m::r", "call:e", "p@m::e");
  Strata strata(facts, formulas);
  std::set<std::string> invalid;
  EXPECT_TRUE(strata.stratify(invalid).empty());
  const auto levels = strata.levels(invalid);
  ASSERT_EQ(levels.size(), 2u);
  EXPECT_EQ(levels.at(0), (std::vector<std::string>{"p@m::e", "p@m::g"}));
  EXPECT_EQ(levels.at(1), (std::vector<std::string>{"p@m::d"}));
  EXPECT_EQ(strata.dependencyOrder({"p@m::g", "p@m::e"}), (std::vector<std::string>{"p@m::e", "p@m::g"}));
}

TEST_F(TestStrata, ANegationThroughRecursionHasNoStratumAndWhatAppliesItIsInvalid) {
  facts.index();
  define("d", "d", true);  // d holds where d does not
  Formula rule;
  rule.where.push_back(literal(LiteralForm::Call, "d"));
  formulas["p@m::r"] = rule;
  facts.record("p@m::r", "call:d", "p@m::d");
  Strata strata(facts, formulas);
  std::set<std::string> invalid;
  EXPECT_EQ(strata.stratify(invalid), (std::vector<std::string>{"p@m::d"}));
  EXPECT_EQ(invalid, (std::set<std::string>{"p@m::d", "p@m::r"}));
  EXPECT_TRUE(strata.levels(invalid).empty());
}

TEST_F(TestStrata, AFormulaIsADefinitionByItsTagAlone) {
  facts.index();
  define("e", "", false);
  formulas["p@m::e"].of = FormulaOf::Rule;  // the same cases, tagged a rule: no stratum
  Strata strata(facts, formulas);
  std::set<std::string> invalid;
  strata.stratify(invalid);
  EXPECT_TRUE(strata.levels(invalid).empty());
}

}  // namespace
