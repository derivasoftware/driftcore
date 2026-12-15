#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

#include "drift/core/rules/Formula.hpp"
#include "drift/core/rules/Literal.hpp"
#include "drift/core/rules/LiteralForm.hpp"
#include "drift/core/rules/Solver.hpp"
#include "drift/core/rules/Term.hpp"
#include "drift/core/rules/TermKind.hpp"
#include "drift/core/rules/Variables.hpp"
#include "rules/MapFacts.hpp"

namespace {

using drift::core::rules::Formula;
using drift::core::rules::Literal;
using drift::core::rules::LiteralForm;
using drift::core::rules::Term;
using drift::core::rules::TermKind;
using drift::core::rules::Variables;
using drift::core::test::MapFacts;
using Solver = drift::core::rules::Solver<MapFacts>;
using Named = std::vector<std::vector<std::pair<std::string, std::string>>>;

/// A body answered over the facts alone (REQ-01662-1): every binding that makes each literal true.
class TestSolver : public ::testing::Test {
 protected:
  MapFacts facts;

  void SetUp() override {
    facts.declare("package", "p");
    facts.declare("module", "p@m", "p");
    facts.declare("class", "p@m::A", "p@m");
    facts.declare("class", "p@m::B", "p@m");
    facts.declare("rule", "p@m::r", "p@m");
    facts.declare("definition", "p@m::d", "p@m");
    facts.relate("inherits", "p@m::A", "p@m::B");
  }

  static Literal literal(LiteralForm form, const std::string& name, std::vector<Term> terms, bool negated = false) {
    Literal l;
    l.form = form;
    l.name = name;
    l.terms = std::move(terms);
    l.negated = negated;
    return l;
  }
  static Term var(const std::string& name, const std::string& field = "") { return Term{name, TermKind::Variable, field, ""}; }
  static Term entity(const std::string& name) { return Term{name, TermKind::Entity, "", ""}; }
  static Term value(const std::string& text) { return Term{text, TermKind::Value, "", ""}; }

  /// The answers of `body`, each as (name, text) pairs: the body solved with the slots of a formula that holds it.
  static Named named(const Solver& solver, const std::vector<Literal>& body, bool selective = false) {
    Formula formula;
    formula.where = body;
    const Variables variables(formula);
    Named out;
    for (const auto& answer :
         solver.solve("p@m::r", body, variables, std::vector<const std::string*>(variables.size(), nullptr), false, selective))
      out.push_back(variables.pairs(answer));
    return out;
  }
};

TEST_F(TestSolver, ARelationBindsWhatItJoins) {
  facts.index();
  const Solver solver(facts, "");
  const auto answers = named(solver, {literal(LiteralForm::Relation, "inherits", {var("x"), var("y")})});
  ASSERT_EQ(answers.size(), 1u);
  EXPECT_EQ(answers[0], (std::vector<std::pair<std::string, std::string>>{{"x", "p@m::A"}, {"y", "p@m::B"}}));
  EXPECT_EQ(facts.readers(), 0);  // every read it started, it ended
}

TEST_F(TestSolver, ANegationTestsWhatAPositiveLiteralBound) {
  facts.index();
  facts.record("p@m::r", "B", "p@m::B");  // the name the rule writes, as the validator resolved it
  const Solver solver(facts, "");
  // the classes that do not inherit B: B itself
  const auto answers = named(solver, {literal(LiteralForm::Kind, "class", {var("c")}),
                                      literal(LiteralForm::Relation, "inherits", {var("c"), entity("B")}, true)});
  ASSERT_EQ(answers.size(), 1u);
  EXPECT_EQ(answers[0], (std::vector<std::pair<std::string, std::string>>{{"c", "p@m::B"}}));
}

TEST_F(TestSolver, ADefinitionAnswersWhatIsDerivedForIt) {
  facts.index();
  facts.record("p@m::r", "call:d", "p@m::d");
  facts.derive("p@m::d", {"p@m::A"});
  const Solver solver(facts, "");
  const auto answers = named(solver, {literal(LiteralForm::Call, "d", {var("x")})});
  ASSERT_EQ(answers.size(), 1u);
  EXPECT_EQ(answers[0], (std::vector<std::pair<std::string, std::string>>{{"x", "p@m::A"}}));
  EXPECT_TRUE(Solver::compares(LiteralForm::Less));
  EXPECT_FALSE(Solver::compares(LiteralForm::Equal));
}

/// The solver keeps what it compiles by the body's address, and a body freed leaves its address to the next. A body
/// written where another was is answered as itself: the address made the same on purpose, one body assigned over the
/// other, so no allocator decides whether the test sees the reuse.
TEST_F(TestSolver, AnswersABodyWrittenWhereAnotherWasAsThatBody) {
  facts.index();
  facts.record("p@m::r", "B", "p@m::B");
  const Solver solver(facts, "");
  std::vector<Literal> body;  // the one place every body below is written in
  const auto count = [&](std::vector<Literal> written) {
    body = std::move(written);
    Formula formula;
    formula.where = body;
    const Variables variables(formula);
    return solver.solve("p@m::r", body, variables, std::vector<const std::string*>(variables.size(), nullptr), false).size();
  };
  EXPECT_EQ(count({literal(LiteralForm::Kind, "class", {var("c")})}), 2u);
  // more literals than the body before: read past what was compiled for it
  EXPECT_EQ(count({literal(LiteralForm::Kind, "class", {var("c")}),
                   literal(LiteralForm::Relation, "inherits", {var("c"), var("x")})}),
            1u);
  // as many literals, another one: what was compiled for the one before answered
  EXPECT_EQ(count({literal(LiteralForm::Kind, "class", {var("c")}),
                   literal(LiteralForm::Relation, "inherits", {var("c"), entity("B")}, true)}),
            1u);
}

/// Solved selectively, a body gives the same answers, and a literal that reads a field of a variable waits until the
/// variable is bound instead of binding it to the value it is compared with.
TEST_F(TestSolver, ASelectiveSolveGivesTheSameAnswersAndWaitsForWhatAFieldReads) {
  facts.declare("class", "p@m::C", "p@m");
  facts.field("p@m::C", "status", "open");
  facts.relate("inherits", "p@m::C", "p@m::B");
  facts.index();
  const Solver solver(facts, "");
  const auto answers = named(solver,
                             {literal(LiteralForm::Equal, "", {var("c", "status"), value("\"open\"")}),
                              literal(LiteralForm::Kind, "class", {var("c")}),
                              literal(LiteralForm::Relation, "inherits", {var("c"), var("x")})},
                             true);
  ASSERT_EQ(answers.size(), 1u);
  EXPECT_EQ(answers[0], (std::vector<std::pair<std::string, std::string>>{{"c", "p@m::C"}, {"x", "p@m::B"}}));
  // the same answers as the solve in written order, for a body whose first literal binds what the others read
  const std::vector<Literal> plain{literal(LiteralForm::Kind, "class", {var("c")}),
                                   literal(LiteralForm::Relation, "inherits", {var("c"), var("x")})};
  EXPECT_EQ(named(solver, plain, true).size(), named(solver, plain).size());
}

TEST_F(TestSolver, AListHoldsAValueAmongItsNamesEachComparedWhole) {
  EXPECT_TRUE(Solver::holds("\"str, list, dict\"", "\"dict\""));
  EXPECT_TRUE(Solver::holds("str, list, dict", "str"));
  EXPECT_FALSE(Solver::holds("\"Dictionary, dict_view\"", "\"dict\""));  // a name holds it only whole
  EXPECT_FALSE(Solver::holds("\"\"", "\"dict\""));
  EXPECT_FALSE(Solver::holds("\"dict\"", "\"\""));  // the empty name is none
  EXPECT_TRUE(Solver::compares(LiteralForm::Has));  // a test: it binds nothing
}

/// An arg literal with no call bound walks the calls of the kind the tool names for them; a tool naming none has none.
TEST_F(TestSolver, AnArgWithNoCallBoundReadsTheCallsOfTheKindTheToolNames) {
  facts.declare("message", "p@m::s.1", "p@m");
  facts.declare("message", "p@m::s.2", "p@m");
  facts.passes("p@m::s.1", {{"amount", "150"}, {"to", "p@m::B"}});  // a name is no value: it is not read
  facts.passes("p@m::s.2", {{"amount", "\"all\""}});
  facts.index();
  const std::vector<Literal> body{literal(LiteralForm::Arg, "amount", {var("m"), var("v")})};
  const auto answers = named(Solver(facts, "message"), body);
  ASSERT_EQ(answers.size(), 2u);
  EXPECT_EQ(answers[0], (std::vector<std::pair<std::string, std::string>>{{"m", "p@m::s.1"}, {"v", "150"}}));
  EXPECT_EQ(answers[1], (std::vector<std::pair<std::string, std::string>>{{"m", "p@m::s.2"}, {"v", "\"all\""}}));
  EXPECT_TRUE(named(Solver(facts, ""), body).empty());
}

}  // namespace
