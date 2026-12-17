#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <stdexcept>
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

/// The core's facts as a tool's own may be (DS-1210, ds's core-only facts): asked before index() read them, they
/// refuse. The core's own facts answer a name and a property from the base unindexed, so only a type like this one
/// tells whether the evaluator reads the facts after it has indexed them.
class FactsReadOnceIndexed : public r::Facts {
 public:
  using r::Facts::Facts;
  void index() {
    r::Facts::index();
    indexed_ = true;
  }
  bool declared(const std::string& id) const {
    asked();
    return r::Facts::declared(id);
  }
  std::string propertyOf(const std::string& id, const std::string& property) const {
    asked();
    return r::Facts::propertyOf(id, property);
  }
  std::string fieldOf(const std::string& id, const std::string& field) const {
    asked();
    return r::Facts::fieldOf(id, field);
  }

 private:
  void asked() const {
    if (!indexed_) throw std::logic_error("the facts are asked before they are read");
  }
  bool indexed_ = false;
};

/// A shop's rules evaluated by the core (DS-1201 T4-2): the shop aisle holds the dairy aisle, a loaf and a basket; the
/// dairy holds milk, priced in EUR, and a second basket; the loaf and ten more items are priced in USD. What breaks a
/// rule goes back to the shop, told in its own codes.
class TestEvaluator : public ::testing::Test {
 protected:
  FactBase base;
  r::FactWords words;
  t::ShopDomain shop;
  t::ShopNames names;
  t::ShopPlaces places;
  t::ShopOutput output;
  const f::Catalogue<f::CodeId> catalogue{t::shopCodes(), t::shopSeverities()};
  const r::Checks<f::CodeId> checks = t::shopChecks(catalogue);
  std::map<std::string, r::Formula> formulas;
  std::unique_ptr<r::Facts> facts;
  std::size_t steps = 0;  ///< the steps the last run's search took

  void SetUp() override {
    words.contains = "contains";
    words.calls = "calls";
    words.name = "#name";
    words.flags = "#flags";
    words.expected = "#expected";
    words.location = "#at";
    words.param = "#param.";
    words.arg = "#arg.";
    for (const char* k : {"shop:aisle", "shop:item", "shop:basket", "shop:policy", "shop:rule", "shop:definition", "shop:table"}) {
      base.kind(k, Perspective::Static, Containment::Keyed);
      for (const char* fld : {"#name", "#flags", "#expected", "price", "currency", "level"}) base.field(k, fld, FieldClass::Semantic);
    }
    for (const char* rel : {"contains", "holds", "calls"}) base.relationKind(rel, false);
    base.entity("shop", "shop:aisle", "");
    base.value("shop", "#name", "shop");
    entity("shop::dairy", "shop:aisle", "dairy");
    entity("shop::milk", "shop:item", "milk", "EUR");
    entity("shop::loaf", "shop:item", "loaf", "USD");
    for (int i = 0; i < 10; ++i) entity("shop::tin" + std::to_string(i), "shop:item", "tin" + std::to_string(i), "USD");
    entity("shop::Cart", "shop:basket", "Cart");
    entity("shop::Bag", "shop:basket", "Bag");
    entity("shop::POL-1", "shop:policy", "POL-1");
    for (const char* rel : {"shop::dairy", "shop::loaf", "shop::Cart"}) base.relation("holds", "shop", rel, "");
    for (const char* rel : {"shop::milk", "shop::Bag"}) base.relation("holds", "shop::dairy", rel, "");
    places.read["shop::loaf"] = {"/w/shop.txt", 4, 1};
    output.formulas = &formulas;
  }

  void entity(const std::string& id, const std::string& kind, const std::string& name, const std::string& currency = "") {
    base.entity(id, kind, "shop");
    base.value(id, "#name", name);
    if (!currency.empty()) base.value(id, "currency", currency);
  }

  /// A formula's entity, under the shop, its name resolving there; `advisory` makes a rule a warning.
  r::Formula& formula(const std::string& name, r::FormulaOf of, bool advisory = false) {
    const std::string id = "shop::" + name;
    entity(id, of == r::FormulaOf::Rule ? "shop:rule" : of == r::FormulaOf::Table ? "shop:table" : "shop:definition", name);
    if (advisory) base.value(id, "level", "advisory");
    names.resolved[{name, "shop"}] = id;
    r::Formula& out = formulas[id];
    out.of = of;
    return out;
  }

  static r::Term var(const std::string& v, const std::string& field = "") { return r::Term{v, r::TermKind::Variable, field}; }
  static r::Literal lit(r::LiteralForm form, const std::string& name, std::vector<r::Term> terms, bool negated = false) {
    r::Literal l;
    l.form = form;
    l.name = name;
    l.terms = std::move(terms);
    l.negated = negated;
    return l;
  }
  static r::Literal currencyIs(const std::string& v, const std::string& currency) {
    return lit(r::LiteralForm::Equal, "", {var(v, "currency"), r::Term{"\"" + currency + "\"", r::TermKind::Value}});
  }

  /// The facts sealed over what the test wrote, and the evaluation run on them.
  std::vector<f::Finding> run(bool everyBreach = false) {
    base.seal();
    facts = std::make_unique<r::Facts>(base, words);
    r::FactsCallbacks callbacks;
    callbacks.holds = [this](const std::string& rule) { return output.holds(rule); };
    facts->callbacks(std::move(callbacks));
    r::Evaluator<r::Facts, f::CodeId> evaluator(shop, names, places, *facts, formulas, checks, output, "calls", everyBreach);
    auto found = evaluator.run();
    steps = evaluator.steps();
    return found;
  }
  std::vector<std::string> codes(const std::vector<f::Finding>& found) const {
    std::vector<std::string> out;
    for (const auto& x : found) out.push_back(x.code);
    return out;
  }
};

/// A holds rule is broken by every binding of its ranges its claim has no answer for: each breach handed back, with
/// where the shop read what breaks it; the findings stop at ten and count the rest in one, unless every breach is asked.
TEST_F(TestEvaluator, AHoldsRuleIsBrokenByEachBindingItsClaimHasNoAnswerFor) {
  r::Formula& euro = formula("euro", r::FormulaOf::Rule);
  euro.ranges.push_back({{"shop:item"}, "i", "", {}});
  euro.claims.push_back({currencyIs("i", "EUR")});
  const auto found = run();
  ASSERT_EQ(output.breaches.size(), 11u);  // the loaf and the ten tins; the milk keeps it
  EXPECT_EQ(output.breaches[0].first, "shop::euro");
  EXPECT_EQ(output.breaches[0].second.bindings, (Pairs{{"i", "shop::loaf"}}));
  EXPECT_EQ(output.breaches[0].second.location.line, 4);
  ASSERT_EQ(found.size(), 11u);  // ten told, the eleventh counted
  EXPECT_EQ(found[0].code, "SHOP-BROKEN");
  EXPECT_EQ(found[0].message, "shop::euro is broken for i = shop::loaf");
  EXPECT_EQ(found[0].bound, (std::vector<std::string>{"shop::loaf"}));
  EXPECT_EQ(found[10].message, "shop::euro is broken 1 more times");
  EXPECT_EQ(output.spoken.size(), 12u);  // what the rule speaks of: every item
}

TEST_F(TestEvaluator, EveryBreachIsItsOwnFindingWhenEveryBreachIsAsked) {
  r::Formula& euro = formula("euro", r::FormulaOf::Rule);
  euro.ranges.push_back({{"shop:item"}, "i", "", {}});
  euro.claims.push_back({currencyIs("i", "EUR")});
  EXPECT_EQ(run(true).size(), 11u);
}

/// A rule whose level is the shop's warning value is told with the shop's warning code.
TEST_F(TestEvaluator, AWarningRuleIsToldWithTheWarningCode) {
  r::Formula& euro = formula("euro", r::FormulaOf::Rule, true);
  euro.ranges.push_back({{"shop:item"}, "i", "", {}});
  euro.claims.push_back({currencyIs("i", "EUR")});
  EXPECT_EQ(run().front().code, "SHOP-ADVISORY-BROKEN");
}

/// A never rule is broken by each answer of its claim, the answer's own bindings its witness; a definition that
/// reaches itself is computed to its fixpoint, and the breach says the case it went through.
TEST_F(TestEvaluator, ANeverRuleIsBrokenByEachAnswerThroughARecursiveDefinition) {
  r::Formula& reaches = formula("reaches", r::FormulaOf::Definition);
  reaches.parameters = {"x", "y"};
  reaches.cases.push_back({lit(r::LiteralForm::Relation, "holds", {var("x"), var("y")})});
  reaches.cases.push_back({lit(r::LiteralForm::Relation, "holds", {var("x"), var("z")}),
                           lit(r::LiteralForm::Call, "reaches", {var("z"), var("y")})});
  r::Formula& nobag = formula("nobag", r::FormulaOf::Rule);
  nobag.ranges.push_back({{"shop:aisle"}, "a", "", {}});
  nobag.never = true;
  nobag.claims.push_back({lit(r::LiteralForm::Call, "reaches", {var("a"), var("y")}), lit(r::LiteralForm::Kind, "shop:basket", {var("y")})});
  const auto found = run();
  std::vector<std::pair<Pairs, Pairs>> breaches;
  for (const auto& b : output.breaches) breaches.push_back({b.second.bindings, b.second.witness});
  // the first answer the search finds for the shop aisle is the basket it reaches through the dairy
  EXPECT_EQ(breaches, (std::vector<std::pair<Pairs, Pairs>>{{{{"a", "shop"}}, {{"y", "shop::Bag"}}},
                                                           {{{"a", "shop::dairy"}}, {{"y", "shop::Bag"}}}}));
  ASSERT_EQ(found.size(), 2u);
  EXPECT_EQ(found[0].message, "shop::nobag is broken for a = shop: y = shop::Bag (reaches: z = shop::dairy)");
  EXPECT_EQ(found[0].bound, (std::vector<std::string>{"shop", "shop::Bag"}));
  EXPECT_EQ(found[1].message, "shop::nobag is broken for a = shop::dairy: y = shop::Bag");
}

/// A definition that negates itself through recursion has no order that decides it: told, and not computed.
TEST_F(TestEvaluator, ADefinitionThatNegatesItselfIsUnstratified) {
  r::Formula& odd = formula("odd", r::FormulaOf::Definition);
  odd.parameters = {"x"};
  odd.cases.push_back({lit(r::LiteralForm::Kind, "shop:item", {var("x")}), lit(r::LiteralForm::Call, "odd", {var("x")}, true)});
  EXPECT_EQ(codes(run()), (std::vector<std::string>{"SHOP-UNSTRATIFIED"}));
}

/// A formula the validator finds a fault in is told and never evaluated: no breach comes of it.
TEST_F(TestEvaluator, AFormulaWithAFaultIsNotEvaluated) {
  r::Formula& bad = formula("bad", r::FormulaOf::Rule);
  bad.ranges.push_back({{"shop:item"}, "i", "", {}});
  bad.claims.push_back({lit(r::LiteralForm::Kind, "shop:fruit", {var("i")})});
  EXPECT_EQ(codes(run()), (std::vector<std::string>{"SHOP-UNKNOWN"}));
  EXPECT_TRUE(output.breaches.empty());
}

/// A word that names a namespace once, or has a constant's identity, is read as that entity and the formula restated
/// to the shop, which keeps it; the rule is evaluated as restated.
TEST_F(TestEvaluator, AWordThatNamesAnEntityIsReadAsItAndTheFormulaRestated) {
  r::Formula& held = formula("held", r::FormulaOf::Rule);
  held.ranges.push_back({{"shop:item"}, "i", "", {}});
  held.claims.push_back({lit(r::LiteralForm::Relation, "holds", {var("shop"), var("i")})});  // `shop` written as a word
  names.resolved[{"shop", "shop"}] = "shop";
  const auto found = run();
  ASSERT_EQ(output.restated.size(), 1u);
  EXPECT_EQ(formulas.at("shop::held").claims[0][0].terms[0].kind, r::TermKind::Entity);  // the shop's own, restated
  EXPECT_EQ(output.breaches.size(), 11u);  // only the loaf is held by the shop itself, of the 12 items
}

/// The evaluator indexes the facts before it reads them, the words a formula writes included: a tool's facts may
/// answer nothing until they are read (DS-1210).
TEST_F(TestEvaluator, TheFactsAreReadOnlyOnceTheEvaluatorHasIndexedThem) {
  r::Formula& held = formula("held", r::FormulaOf::Rule);
  held.ranges.push_back({{"shop:item"}, "i", "", {}});
  held.claims.push_back({lit(r::LiteralForm::Relation, "holds", {var("shop"), var("i")})});  // `shop` written as a word
  names.resolved[{"shop", "shop"}] = "shop";
  base.seal();
  FactsReadOnceIndexed indexedFirst(base, words);
  r::FactsCallbacks callbacks;
  callbacks.holds = [this](const std::string& rule) { return output.holds(rule); };
  indexedFirst.callbacks(std::move(callbacks));
  r::Evaluator<FactsReadOnceIndexed, f::CodeId> evaluator(shop, names, places, indexedFirst, formulas, checks, output, "calls", false);
  std::vector<f::Finding> found;
  ASSERT_NO_THROW(found = evaluator.run());
  ASSERT_EQ(output.restated.size(), 1u);  // the word read as the shop, as over the core's own facts
  EXPECT_EQ(output.breaches.size(), 11u);
}

/// A rule whose where binds two of its ranges from fewer facts than walking them makes is decided from the where's side
/// (DS-1273): the same breaches walking the ranges finds, each once, a range the where does not bind still walked, in
/// fewer steps than walking the ranges binds.
TEST_F(TestEvaluator, ARuleWhoseWhereBindsItsRangesIsDecidedFromItsWhereWithTheBreachesWalkingFinds) {
  r::Formula& held = formula("held-in-euro", r::FormulaOf::Rule);
  held.ranges.push_back({{"shop:aisle"}, "a", "", {}});
  held.ranges.push_back({{"shop:basket"}, "b", "", {}});  // not in the where: walked
  held.ranges.push_back({{"shop:item"}, "i", "", {}});
  held.where.push_back(lit(r::LiteralForm::Relation, "holds", {var("a"), var("i")}));
  held.claims.push_back({currencyIs("i", "EUR")});
  run(true);
  std::vector<Pairs> broken;
  for (const auto& b : output.breaches) broken.push_back(b.second.bindings);
  std::sort(broken.begin(), broken.end());
  // the aisles hold the loaf (USD) and the milk (EUR): the loaf breaks it, with each basket
  EXPECT_EQ(broken, (std::vector<Pairs>{{{"a", "shop"}, {"b", "shop::Bag"}, {"i", "shop::loaf"}},
                                        {{"a", "shop"}, {"b", "shop::Cart"}, {"i", "shop::loaf"}}}));
  EXPECT_LT(steps, 2u * 2u * 12u);  // walking the three ranges binds 48, a step each at least: 178 steps before DS-1273, 28 now
}

/// A table's filter that binds its ranges from fewer facts is solved from its side too (DS-1273): the rows walking finds.
TEST_F(TestEvaluator, ATableWhoseFilterBindsItsRangesHasTheRowsWalkingFinds) {
  r::Formula& stock = formula("stock", r::FormulaOf::Table);
  stock.ranges.push_back({{"shop:aisle"}, "a", "", {}});
  stock.ranges.push_back({{"shop:item"}, "i", "", {}});
  stock.filter.push_back(lit(r::LiteralForm::Relation, "holds", {var("a"), var("i")}));
  stock.columns.push_back({"aisle", r::ColumnForm::Field, "a", "name", "", {}, {}});
  stock.columns.push_back({"item", r::ColumnForm::Field, "i", "name", "", {}, {}});
  run();
  ASSERT_EQ(output.tables.size(), 1u);
  std::vector<std::vector<std::string>> rows = output.tables[0].second.rows;
  std::sort(rows.begin(), rows.end());
  EXPECT_EQ(rows, (std::vector<std::vector<std::string>>{{"dairy", "milk"}, {"shop", "loaf"}}));
}

/// A table: a row per binding of its ranges that passes its where, a cell per column; a field, what the entity is,
/// what it relates to, whether a body holds, and whether a rule holds.
TEST_F(TestEvaluator, ATableHasARowPerBindingAndACellPerColumn) {
  r::Formula& euro = formula("euro", r::FormulaOf::Rule);
  euro.ranges.push_back({{"shop:item"}, "i", "", {}});
  euro.claims.push_back({currencyIs("i", "EUR")});
  r::Formula& aisles = formula("aisles", r::FormulaOf::Table);
  aisles.ranges.push_back({{"shop:aisle"}, "a", "", {}});
  aisles.columns.push_back({"name", r::ColumnForm::Field, "a", "name", "", {}, {}});
  aisles.columns.push_back({"kind", r::ColumnForm::Property, "a", "", "kind", {}, {}});
  aisles.columns.push_back({"baskets", r::ColumnForm::Related, "b", "", "",
                            {lit(r::LiteralForm::Relation, "holds", {var("a"), var("b")}), lit(r::LiteralForm::Kind, "shop:basket", {var("b")})}, {}});
  aisles.columns.push_back({"milk", r::ColumnForm::Holds, "", "", "",
                            {lit(r::LiteralForm::Relation, "holds", {var("a"), var("m")}), currencyIs("m", "EUR")}, {}});
  r::Formula& rules = formula("rules", r::FormulaOf::Table);
  rules.ranges.push_back({{"shop:rule"}, "r", "", {}});
  rules.columns.push_back({"holds", r::ColumnForm::Field, "r", "holds", "", {}, {}});
  const auto found = run();
  for (const auto& x : found) EXPECT_EQ(x.code, "SHOP-BROKEN") << x.message;
  ASSERT_EQ(output.tables.size(), 2u);
  const r::Tabulated& a = output.tables[0].first == "shop::aisles" ? output.tables[0].second : output.tables[1].second;
  EXPECT_EQ(a.columns, (std::vector<std::string>{"name", "kind", "baskets", "milk"}));
  EXPECT_EQ(a.rows, (std::vector<std::vector<std::string>>{{"shop", "shop:aisle", "Cart", "no"}, {"dairy", "shop:aisle", "Bag", "yes"}}));
  EXPECT_EQ(a.kinds[0][3], "against");
  EXPECT_EQ(a.ids, (std::vector<std::string>{"shop", "shop::dairy"}));
  const r::Tabulated& b = output.tables[0].first == "shop::rules" ? output.tables[0].second : output.tables[1].second;
  EXPECT_EQ(b.rows, (std::vector<std::vector<std::string>>{{"broken"}}));  // the rule the loaf breaks
}

}  // namespace
