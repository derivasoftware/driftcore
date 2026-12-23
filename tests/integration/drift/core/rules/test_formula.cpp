#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/finding/Location.hpp"
#include "drift/core/rules/Formula.hpp"
#include "drift/core/rules/FormulaOf.hpp"
#include "drift/core/rules/Literal.hpp"
#include "drift/core/rules/LiteralForm.hpp"
#include "drift/core/rules/Range.hpp"
#include "drift/core/rules/TableColumn.hpp"
#include "drift/core/rules/Term.hpp"
#include "drift/core/rules/TermKind.hpp"
#include "drift/core/rules/WrittenClause.hpp"

namespace {

using namespace drift::core::rules;
using drift::core::finding::Location;

Term var(const std::string& name, const std::string& field = "") { return Term{name, TermKind::Variable, field}; }

/// A tool's binder makes a rule, a definition and a table into formulas, each tagged with what it is; an engine reads
/// each by its tag and its parts alone, never by the tool's kind of the entity it was written in.
// @verifies VER-01638-1
TEST(TestFormula, ARuleADefinitionAndATableAreFormulasAnEngineTellsApartByTheirTag) {
  // rule: for function|method f in shop where not tested(f) never public(f)
  Formula rule;
  rule.ranges = {Range{{"function", "method"}, "f", "shop", Location{"rules.ds", 1, 3}}};
  rule.where = {Literal{LiteralForm::Call, true, "tested", {var("f")}}};
  rule.claims = {{Literal{LiteralForm::Flag, false, "public", {var("f")}}}};
  rule.never = true;
  rule.written = {WrittenClause{"for", Location{"rules.ds", 1, 3}, {Location{"rules.ds", 1, 7}}},
                  WrittenClause{"where", Location{"rules.ds", 2, 3}, {Location{"rules.ds", 2, 9}}},
                  WrittenClause{"never", Location{"rules.ds", 3, 3}, {Location{"rules.ds", 3, 9}}}};
  // definition: tested(x, t = "unit") if verifies(t, x); if has(x.types, t)
  Formula definition;
  definition.of = FormulaOf::Definition;
  definition.parameters = {"x", "t"};
  definition.cases = {{Literal{LiteralForm::Relation, false, "verifies", {var("t"), var("x")}}},
                      {Literal{LiteralForm::Has, false, "", {var("x", "types"), var("t")}}}};
  // table: for class c, columns name and status, where c.status = "draft"
  Formula table;
  table.of = FormulaOf::Table;
  table.ranges = {Range{{"class"}, "c", ""}};
  table.columns = {TableColumn{"name", ColumnForm::Property, "c", "", "name"}, TableColumn{"status", ColumnForm::Field, "c", "status"}};
  table.filter = {Literal{LiteralForm::Equal, false, "", {var("c", "status"), Term{"\"draft\"", TermKind::Value}}}};
  table.where = table.filter;

  const std::vector<Formula> bound{rule, definition, table};
  std::vector<FormulaOf> tags;
  for (const Formula& f : bound) tags.push_back(f.of);
  EXPECT_EQ(tags, (std::vector<FormulaOf>{FormulaOf::Rule, FormulaOf::Definition, FormulaOf::Table}));

  EXPECT_EQ(bound[0].ranges[0].kinds.size(), 2u);
  EXPECT_TRUE(bound[0].never);
  EXPECT_TRUE(bound[0].where[0].negated);
  EXPECT_EQ(bound[0].written.size(), 3u);
  EXPECT_EQ(bound[0].written[2].key, "never");
  EXPECT_TRUE(bound[1].ranges.empty());
  EXPECT_EQ(bound[1].cases.size(), 2u);
  EXPECT_EQ(bound[1].cases[1][0].form, LiteralForm::Has);
  EXPECT_EQ(bound[1].cases[1][0].terms[0].field, "types");
  EXPECT_EQ(bound[2].columns[0].form, ColumnForm::Property);
  EXPECT_EQ(bound[2].filter[0].terms[1].kind, TermKind::Value);
  EXPECT_TRUE(bound[2].claims.empty());
}

}  // namespace
