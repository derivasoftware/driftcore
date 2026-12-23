#include <gtest/gtest.h>

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/facts/FactBase.hpp"
#include "drift/core/finding/Catalogue.hpp"
#include "drift/core/finding/CodeId.hpp"
#include "drift/core/rules/Evaluator.hpp"
#include "drift/core/rules/Facts.hpp"
#include "drift/core/rules/FactsCallbacks.hpp"
#include "drift/core/rules/Formula.hpp"
#include "rules/ShopTool.hpp"

namespace {

namespace r = drift::core::rules;
namespace f = drift::core::finding;
namespace t = drift::core::test;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Perspective;
using Pairs = std::vector<std::pair<std::string, std::string>>;

/// The core's evaluator over a tool that is not DriftSpec (DS-1201 T4-2): the shop's facts in a FactBase, its domain,
/// names, places, checks and output lent through the seams, and its formulas as it keeps them. A definition computed to
/// its fixpoint, a rule over a base kind it breaks, a never rule broken through that definition, a warning rule, a
/// rule with a fault and a table that says which rules hold: each breach and the table handed back to the shop, each
/// finding in its own code at the place it read what breaks the rule, and what each rule speaks of; the rule with a
/// fault is told and not evaluated.
// @verifies VER-01673-1
TEST(TestEvaluation, AToolsRulesAreEvaluatedOverItsFactsAndWhatBreaksThemHandedBackInItsOwnWords) {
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
  for (const char* k : {"shop:aisle", "shop:item", "shop:basket", "shop:rule", "shop:definition", "shop:table"}) {
    base.kind(k, Perspective::Static, Containment::Keyed);
    for (const char* fld : {"#name", "#flags", "#expected", "currency", "level"}) base.field(k, fld, FieldClass::Semantic);
  }
  for (const char* rel : {"contains", "holds", "calls"}) base.relationKind(rel, false);
  t::ShopNames names;
  const auto entity = [&](const std::string& id, const std::string& k, const std::string& name) {
    base.entity(id, k, "shop");
    base.value(id, "#name", name);
    names.resolved[{name, "shop"}] = id;
  };
  base.entity("shop", "shop:aisle", "");
  base.value("shop", "#name", "shop");
  entity("shop::dairy", "shop:aisle", "dairy");
  entity("shop::milk", "shop:item", "milk");
  base.value("shop::milk", "currency", "EUR");
  entity("shop::loaf", "shop:item", "loaf");
  base.value("shop::loaf", "currency", "USD");
  entity("shop::Bag", "shop:basket", "Bag");
  for (const char* id : {"shop::static-in-euro", "shop::no-basket-below", "shop::loose-euro", "shop::broken"})
    entity(id, "shop:rule", id + 6);
  base.value("shop::loose-euro", "level", "advisory");
  entity("shop::below", "shop:definition", "below");
  entity("shop::rules", "shop:table", "rules");
  base.relation("holds", "shop", "shop::dairy", "");
  base.relation("holds", "shop", "shop::loaf", "");
  base.relation("holds", "shop::dairy", "shop::milk", "");
  base.relation("holds", "shop::dairy", "shop::Bag", "");
  base.seal();

  const auto var = [](const std::string& v, const std::string& field = "") { return r::Term{v, r::TermKind::Variable, field}; };
  const auto lit = [](r::LiteralForm form, const std::string& name, std::vector<r::Term> terms, bool negated = false) {
    r::Literal l;
    l.form = form;
    l.name = name;
    l.terms = std::move(terms);
    l.negated = negated;
    return l;
  };
  const r::Literal euro = lit(r::LiteralForm::Equal, "", {var("x", "currency"), r::Term{"\"EUR\"", r::TermKind::Value}});
  std::map<std::string, r::Formula> formulas;
  r::Formula& below = formulas["shop::below"];  // what an aisle holds, at any depth
  below.of = r::FormulaOf::Definition;
  below.parameters = {"a", "x"};
  below.cases.push_back({lit(r::LiteralForm::Relation, "holds", {var("a"), var("x")})});
  below.cases.push_back({lit(r::LiteralForm::Relation, "holds", {var("a"), var("z")}), lit(r::LiteralForm::Call, "below", {var("z"), var("x")})});
  r::Formula& inEuro = formulas["shop::static-in-euro"];  // static is a base: every item is priced in euro
  inEuro.ranges.push_back({{"static"}, "x", "", {}});
  inEuro.where.push_back(lit(r::LiteralForm::Kind, "shop:item", {var("x")}));
  inEuro.claims.push_back({euro});
  r::Formula& noBasket = formulas["shop::no-basket-below"];
  noBasket.ranges.push_back({{"shop:aisle"}, "a", "", {}});
  noBasket.never = true;
  noBasket.claims.push_back({lit(r::LiteralForm::Call, "below", {var("a"), var("b")}), lit(r::LiteralForm::Kind, "shop:basket", {var("b")})});
  r::Formula& loose = formulas["shop::loose-euro"];
  loose.ranges.push_back({{"shop:item"}, "x", "", {}});
  loose.claims.push_back({euro});
  r::Formula& broken = formulas["shop::broken"];
  broken.ranges.push_back({{"shop:item"}, "x", "", {}});
  broken.claims.push_back({lit(r::LiteralForm::Call, "below", {var("x")})});  // one argument, it takes two
  r::Formula& rules = formulas["shop::rules"];
  rules.of = r::FormulaOf::Table;
  rules.ranges.push_back({{"shop:rule"}, "r", "", {}});
  rules.columns.push_back({"rule", r::ColumnForm::Field, "r", "name", "", {}, {}});
  rules.columns.push_back({"holds", r::ColumnForm::Field, "r", "holds", "", {}, {}});

  const t::ShopDomain shop;
  t::ShopPlaces places;
  places.read["shop::loaf"] = {"/w/shop.txt", 7, 3};
  t::ShopOutput output;
  output.formulas = &formulas;
  const f::Catalogue<f::CodeId> catalogue(t::shopCodes(), t::shopSeverities());
  const auto checks = t::shopChecks(catalogue);
  r::Facts facts(base, words, {{"static", {"shop:aisle", "shop:item", "shop:basket"}}});  // the static kinds, by descent
  r::FactsCallbacks callbacks;
  callbacks.holds = [&output](const std::string& rule) { return output.holds(rule); };
  facts.callbacks(std::move(callbacks));

  r::Evaluator<r::Facts, f::CodeId> evaluator(shop, names, places, facts, formulas, checks, output, "calls");
  std::vector<std::pair<std::string, std::string>> found;
  for (const auto& x : evaluator.run()) found.push_back({x.code, x.message});
  EXPECT_EQ(found, (std::vector<std::pair<std::string, std::string>>{
                       {"SHOP-ARITY", "shop::broken applies shop::below to 1 arguments; it takes 2"},
                       {"SHOP-ADVISORY-BROKEN", "shop::loose-euro is broken for x = shop::loaf"},
                       {"SHOP-BROKEN", "shop::no-basket-below is broken for a = shop: b = shop::Bag (below: z = shop::dairy)"},
                       {"SHOP-BROKEN", "shop::no-basket-below is broken for a = shop::dairy: b = shop::Bag"},
                       {"SHOP-BROKEN", "shop::static-in-euro is broken for x = shop::loaf"}}));
  std::vector<std::string> broke;
  for (const auto& b : output.breaches) broke.push_back(b.first);
  EXPECT_EQ(broke, (std::vector<std::string>{"shop::loose-euro", "shop::no-basket-below", "shop::no-basket-below", "shop::static-in-euro"}));
  EXPECT_EQ(output.breaches.back().second.bindings, (Pairs{{"x", "shop::loaf"}}));
  EXPECT_EQ(output.breaches.back().second.location.line, 7);  // where the shop read the loaf
  ASSERT_EQ(output.tables.size(), 1u);
  EXPECT_EQ(output.tables[0].second.rows, (std::vector<std::vector<std::string>>{
                                              {"broken", "not evaluated"}, {"loose-euro", "broken"}, {"no-basket-below", "broken"}, {"static-in-euro", "broken"}}));
  EXPECT_FALSE(output.spoken.empty());
}

}  // namespace
