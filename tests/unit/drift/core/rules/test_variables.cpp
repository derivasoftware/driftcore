#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

#include "drift/core/rules/Formula.hpp"
#include "drift/core/rules/Literal.hpp"
#include "drift/core/rules/LiteralForm.hpp"
#include "drift/core/rules/Term.hpp"
#include "drift/core/rules/TermKind.hpp"
#include "drift/core/rules/Variables.hpp"

namespace {

using drift::core::rules::LiteralForm;

/// The variables of a formula and their slots (REQ-01662-1): every variable once, in the order of the names, and bindings
/// ordered as a map of name to text would order them.
class TestVariables : public ::testing::Test {
 protected:
  static drift::core::rules::Literal literal(LiteralForm form, const std::string& name, std::vector<drift::core::rules::Term> terms) {
    drift::core::rules::Literal l;
    l.form = form;
    l.name = name;
    l.terms = std::move(terms);
    return l;
  }
  drift::core::rules::Formula formula() const {
    drift::core::rules::Formula f;
    f.ranges.push_back({{"class"}, "c", "", {}});
    f.where.push_back(literal(LiteralForm::Relation, "inherits",
                              {{"c", drift::core::rules::TermKind::Variable}, {"b", drift::core::rules::TermKind::Variable}}));
    f.claims.push_back(
        {literal(LiteralForm::In, "", {{"c", drift::core::rules::TermKind::Variable}, {"p", drift::core::rules::TermKind::Entity}})});
    return f;
  }
  const std::string a = "A", z = "Z";
};

TEST_F(TestVariables, EachVariableHasOneSlotInTheOrderOfTheNames) {
  const drift::core::rules::Variables variables(formula());
  ASSERT_EQ(variables.size(), 2u);  // b and c; p is no variable
  EXPECT_EQ(variables.name(0), "b");
  EXPECT_EQ(variables.name(1), "c");
  EXPECT_EQ(variables.slotOf("c"), 1);
  EXPECT_EQ(variables.slotOf("p"), -1);
}

TEST_F(TestVariables, BindingsAreOrderedAsAMapOfNameToTextWouldBe) {
  const drift::core::rules::Variables variables(formula());
  const std::vector<const std::string*> onlyC{nullptr, &a}, bothA{&a, &a}, bZ{&z, &a};
  EXPECT_TRUE(variables.before(bothA, onlyC));  // (b, A) comes before (c, A)
  EXPECT_FALSE(variables.before(onlyC, bothA));
  EXPECT_TRUE(variables.before(bothA, bZ));      // same name, A before Z
  EXPECT_FALSE(variables.before(bothA, bothA));  // equal is not before
  EXPECT_EQ(variables.pairs(bZ), (std::vector<std::pair<std::string, std::string>>{{"b", "Z"}, {"c", "A"}}));
}

/// the slots of a body are kept by its address, and a body freed leaves its address to the next. A body
/// written where another was gets its own slots: the address made the same on purpose, one body assigned over the
/// other, so no allocator decides whether the test sees the reuse.
TEST_F(TestVariables, ABodyWrittenWhereAnotherWasGetsItsOwnSlots) {
  const drift::core::rules::Formula f = formula();
  const drift::core::rules::Variables variables(f);
  const drift::core::rules::Term b{"b", drift::core::rules::TermKind::Variable};
  const drift::core::rules::Term c{"c", drift::core::rules::TermKind::Variable};
  std::vector<drift::core::rules::Literal> body{literal(LiteralForm::Kind, "class", {c})};  // the one place both are written
  EXPECT_EQ(variables.slotsOf(body), (drift::core::rules::Variables::Slots{{1}}));
  body = {literal(LiteralForm::Relation, "inherits", {b, c}), literal(LiteralForm::Kind, "class", {b})};
  EXPECT_EQ(variables.slotsOf(body), (drift::core::rules::Variables::Slots{{0, 1}, {0}}));
}

}  // namespace
