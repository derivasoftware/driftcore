#include <gtest/gtest.h>

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/facts/FactBase.hpp"
#include "drift/core/finding/Catalogue.hpp"
#include "drift/core/finding/CodeId.hpp"
#include "drift/core/rules/Facts.hpp"
#include "drift/core/rules/Formula.hpp"
#include "drift/core/rules/RuleValidator.hpp"
#include "rules/ShopTool.hpp"

namespace {

namespace r = drift::core::rules;
namespace f = drift::core::finding;
namespace t = drift::core::test;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Perspective;

/// The core's rule validator over a tool that is not DriftSpec (DS-1201 T4-1): the shop's facts in a FactBase, its domain,
/// names, places and checks lent through the seams, and its formulas as it states them. A rule over a kind under a base,
/// a definition it applies, a table, and a rule that breaks every check the validator makes: each finding in the shop's
/// own code and severity, at the place the shop read it, in the order the validator meets it; a relation that never
/// leaves or reaches the kind it is bound to is told, and the body that rests on it, by a literal not negated, matches
/// nothing.
// @verifies VER-01672-1
TEST(TestValidation, AToolsFormulasAreCheckedInItsOwnWordsBeforeTheyAreEvaluated) {
  FactBase base;
  r::FactWords words;
  words.contains = "contains";
  words.calls = "calls";
  words.name = "#name";
  words.flags = "#flags";
  words.expected = "#expected";
  words.location = "#at";
  words.param = "#param.";
  words.arg = "#arg.";
  for (const char* k : {"shop:aisle", "shop:item", "shop:checkout", "shop:rule", "shop:definition", "shop:table"}) {
    base.kind(k, Perspective::Static, Containment::Keyed);
    for (const char* fld : {"#name", "#flags", "#expected", "price", "currency"}) base.field(k, fld, FieldClass::Semantic);
  }
  for (const char* rel : {"contains", "holds", "calls"}) base.relationKind(rel, false);
  const auto entity = [&](const std::string& id, const std::string& k, const std::string& name) {
    base.entity(id, k, "shop");
    base.value(id, "#name", name);
  };
  base.entity("shop", "shop:aisle", "");
  entity("shop::milk", "shop:item", "milk");
  entity("shop::pay", "shop:checkout", "pay");
  for (const char* id : {"shop::good", "shop::bad"}) entity(id, "shop:rule", id + 6);
  entity("shop::stocked", "shop:definition", "stocked");
  entity("shop::list", "shop:table", "list");
  base.seal();
  r::Facts facts(base, words);
  facts.index();

  const t::ShopDomain shop;
  t::ShopNames names;
  names.resolved[{"stocked", "shop"}] = "shop::stocked";
  t::ShopPlaces places;
  const f::Catalogue<f::CodeId> catalogue(t::shopCodes(), t::shopSeverities());
  const auto checks = t::shopChecks(catalogue);

  const auto var = [](const std::string& v, const std::string& field = "") { return r::Term{v, r::TermKind::Variable, field}; };
  const auto lit = [](r::LiteralForm form, const std::string& name, std::vector<r::Term> terms, bool negated = false) {
    r::Literal l;
    l.form = form;
    l.name = name;
    l.terms = std::move(terms);
    l.negated = negated;
    l.location = {"/w/shop.ds", 20, 5};
    return l;
  };
  std::map<std::string, r::Formula> formulas;
  r::Formula& stocked = formulas["shop::stocked"];
  stocked.of = r::FormulaOf::Definition;
  stocked.parameters = {"a"};
  stocked.cases.push_back({lit(r::LiteralForm::Kind, "shop:aisle", {var("a")})});
  r::Formula& good = formulas["shop::good"];  // every static thing an aisle holds is stocked: static is a base
  good.ranges.push_back({{"shop:aisle"}, "a", "", {}});
  good.where.push_back(lit(r::LiteralForm::Relation, "holds", {var("a"), var("x")}));
  good.where.push_back(lit(r::LiteralForm::Kind, "static", {var("x")}));
  good.claims.push_back({lit(r::LiteralForm::Call, "stocked", {var("a")})});
  r::Formula& list = formulas["shop::list"];
  list.of = r::FormulaOf::Table;
  list.ranges.push_back({{"shop:item"}, "i", "", {}});
  list.columns.push_back({"price", r::ColumnForm::Field, "i", "price", "", {}, {}});
  r::Formula& bad = formulas["shop::bad"];
  bad.ranges.push_back({{"shop:checkout"}, "c", "", {}});
  bad.claims.push_back({lit(r::LiteralForm::Relation, "holds", {var("c"), var("x")}),       // holds never leaves a checkout
                        lit(r::LiteralForm::Call, "stocked", {var("c"), var("c")}),          // two arguments, it takes one
                        lit(r::LiteralForm::Equal, "", {var("c", "currency"), {"\"JPY\"", r::TermKind::Value}}),  // never JPY
                        lit(r::LiteralForm::Relation, "holds", {var("y"), var("c")}, true)});  // y bound by nothing

  r::RuleValidator<r::Facts, f::CodeId> validator(shop, names, places, facts, formulas, checks);
  std::vector<std::pair<std::string, std::string>> resolved;
  for (const char* id : {"shop::stocked", "shop::good", "shop::list"}) {
    EXPECT_TRUE(validator.validate(id, formulas[id], resolved)) << id;
    validator.checkVacuity(id, formulas[id]);
  }
  EXPECT_TRUE(validator.take().empty());
  EXPECT_EQ(resolved, (std::vector<std::pair<std::string, std::string>>{{"call:stocked", "shop::stocked"}}));

  EXPECT_FALSE(validator.validate("shop::bad", bad, resolved));
  validator.checkVacuity("shop::bad", bad);
  std::vector<std::string> codes;
  for (const auto& found : validator.take()) {
    codes.push_back(found.code);
    EXPECT_EQ(found.subject, "shop::bad");
    EXPECT_EQ(found.location.file, "/w/shop.ds");
    EXPECT_TRUE(catalogue.severityOf(found.severity).fails || found.code == "SHOP-NEVER-JOINS");
  }
  // the negated holds never reaches a checkout either: told, though a not that matches nothing leaves its body to be tested
  EXPECT_EQ(codes, (std::vector<std::string>{"SHOP-ARITY", "SHOP-UNKNOWN", "SHOP-UNSAFE", "SHOP-NEVER-JOINS", "SHOP-NEVER-JOINS"}));
  EXPECT_TRUE(validator.matchesNothing(bad.claims[0]));
  EXPECT_FALSE(validator.matchesNothing(good.where));
}

}  // namespace
