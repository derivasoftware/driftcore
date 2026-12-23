#include <gtest/gtest.h>

#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/rules/DistinctAnswers.hpp"
#include "drift/core/rules/Formula.hpp"
#include "drift/core/rules/FormulaOf.hpp"
#include "drift/core/rules/Literal.hpp"
#include "drift/core/rules/LiteralForm.hpp"
#include "drift/core/rules/Solver.hpp"
#include "drift/core/rules/Strata.hpp"
#include "drift/core/rules/Term.hpp"
#include "drift/core/rules/TermKind.hpp"
#include "drift/core/rules/Variables.hpp"
#include "rules/MapFacts.hpp"

namespace {

using namespace drift::core::rules;
using drift::core::test::MapFacts;

Literal literal(LiteralForm form, const std::string& name, std::vector<Term> terms, bool negated = false) {
  Literal l;
  l.form = form;
  l.name = name;
  l.terms = std::move(terms);
  l.negated = negated;
  return l;
}
Term var(const std::string& name) { return Term{name, TermKind::Variable, "", ""}; }
Term entity(const std::string& name) { return Term{name, TermKind::Entity, "", ""}; }

/// The search over facts a tool hands it (REQ-01662-1): the definitions placed in strata, each derived to its fixpoint
/// in the order the strata give, a recursive one by passes, and a rule answered over what they derived, by the core's
/// search alone and with no kind of the tool's in it.
class TestSearch : public ::testing::Test {
 protected:
  MapFacts facts;
  std::map<std::string, Formula> formulas;

  void SetUp() override {
    for (const char* c : {"p::A", "p::B", "p::C", "p::D", "p::Root"}) facts.declare("class", c, "p");
    facts.declare("package", "p");
    facts.relate("inherits", "p::A", "p::B");
    facts.relate("inherits", "p::B", "p::C");
    facts.relate("inherits", "p::C", "p::Root");
    facts.index();

    Formula reaches;  // reaches(x, y): y is above x, at any depth
    reaches.of = FormulaOf::Definition;
    reaches.parameters = {"x", "y"};
    reaches.cases.push_back({literal(LiteralForm::Relation, "inherits", {var("x"), var("y")})});
    reaches.cases.push_back({literal(LiteralForm::Relation, "inherits", {var("x"), var("z")}),
                             literal(LiteralForm::Call, "reaches", {var("z"), var("y")})});
    formulas["p::reaches"] = reaches;
    facts.record("p::reaches", "call:reaches", "p::reaches");

    Formula rooted;  // rooted(x): x reaches Root
    rooted.of = FormulaOf::Definition;
    rooted.parameters = {"x"};
    rooted.cases.push_back({literal(LiteralForm::Call, "reaches", {var("x"), entity("Root")})});
    formulas["p::rooted"] = rooted;
    facts.record("p::rooted", "call:reaches", "p::reaches");
    facts.record("p::rooted", "Root", "p::Root");

    Formula rule;  // the classes that are not rooted
    rule.where = {literal(LiteralForm::Kind, "class", {var("c")}), literal(LiteralForm::Call, "rooted", {var("c")}, true)};
    formulas["p::r"] = rule;
    facts.record("p::r", "call:rooted", "p::rooted");
  }

  /// Derives each valid definition, stratum by stratum: once, in dependency order, or by passes until a pass derives
  /// nothing new when the stratum recurses.
  void derive(const Solver<MapFacts>& solver, Strata<MapFacts>& strata, const std::set<std::string>& invalid) {
    for (const auto& level : strata.levels(invalid)) {
      const std::vector<std::string> order = strata.dependencyOrder(level.second);
      const bool recursive = order.empty();
      for (bool grew = true; grew;) {
        grew = false;
        for (const std::string& d : recursive ? level.second : order) grew = pass(solver, d) || grew;
        if (!recursive) break;
      }
    }
  }

  /// One pass over a definition's cases: whether it derived a tuple it did not hold.
  bool pass(const Solver<MapFacts>& solver, const std::string& d) {
    const Formula& f = formulas.at(d);
    const Variables variables(f);
    std::vector<int> slots;
    for (const std::string& p : f.parameters) slots.push_back(variables.slotOf(p));
    bool grew = false;
    for (const auto& body : f.cases) {
      DistinctAnswers answers(slots);
      solver.solveDistinct(d, body, variables, answers);
      for (std::size_t k = 0; k < answers.size(); ++k) {
        std::vector<std::string> tuple;
        for (std::size_t i = 0; i < slots.size(); ++i) tuple.push_back(*answers.row(k)[i]);
        grew = facts.derive(d, tuple) || grew;
      }
    }
    return grew;
  }
};

// @verifies VER-01662-1
TEST_F(TestSearch, ARuleIsAnsweredOverDefinitionsDerivedInTheirStrataARecursiveOneToItsFixpoint) {
  Strata<MapFacts> strata(facts, formulas);
  std::set<std::string> invalid;
  ASSERT_TRUE(strata.stratify(invalid).empty());
  EXPECT_EQ(strata.levels(invalid).size(), 1u);  // nothing negated among the definitions: one stratum
  const Solver<MapFacts> solver(facts, "");
  derive(solver, strata, invalid);

  const Extension* reaches = facts.derived("p::reaches");
  ASSERT_NE(reaches, nullptr);
  EXPECT_EQ(reaches->size(), 6u);  // A-B, B-C, C-Root, A-C, B-Root, A-Root
  ASSERT_NE(facts.derived("p::rooted"), nullptr);
  EXPECT_EQ(facts.derived("p::rooted")->size(), 3u);  // A, B, C

  const Formula& rule = formulas.at("p::r");
  const Variables variables(rule);
  std::vector<std::string> unrooted;
  for (const auto& answer : solver.solve("p::r", rule.where, variables,
                                         std::vector<const std::string*>(variables.size(), nullptr), false))
    unrooted.push_back(*answer[static_cast<std::size_t>(variables.slotOf("c"))]);
  EXPECT_EQ(unrooted, (std::vector<std::string>{"p::D", "p::Root"}));
  EXPECT_GT(solver.steps(), 0u);    // counted, the same for the same facts
  EXPECT_EQ(facts.readers(), 0);  // every read a solve started, it ended
}

}  // namespace
