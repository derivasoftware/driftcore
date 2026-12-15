#include <gtest/gtest.h>

#include <map>
#include <memory>
#include <set>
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

/// A formula checked before it is evaluated (DS-1201 T4-1): what it names is the shop's, what it binds is bound, what
/// it compares can be, and what can never match is said; every finding in the shop's own codes.
class TestRuleValidator : public ::testing::Test {
 protected:
  FactBase base;
  r::FactWords words;
  t::ShopDomain shop;
  t::ShopNames names;
  t::ShopPlaces places;
  const f::Catalogue<f::CodeId> catalogue{t::shopCodes(), t::shopSeverities()};
  const r::Checks<f::CodeId> checks = t::shopChecks(catalogue);
  std::map<std::string, r::Formula> formulas;
  std::unique_ptr<r::Facts> facts;
  std::vector<std::pair<std::string, std::string>> resolved;

  void SetUp() override {
    words.contains = "contains";
    words.calls = "calls";
    words.name = "#name";
    words.flags = "#flags";
    words.expected = "#expected";
    words.location = "#at";
    words.param = "#param.";
    words.arg = "#arg.";
    for (const char* k : {"shop:aisle", "shop:item", "shop:basket", "shop:policy", "shop:rule", "shop:definition"}) {
      base.kind(k, Perspective::Static, Containment::Keyed);
      for (const char* fld : {"#name", "#flags", "#expected", "price", "currency", "level"}) base.field(k, fld, FieldClass::Semantic);
      base.field(k, "#at", FieldClass::Cosmetic);
    }
    base.relationKind("contains", false);
    base.relationKind("holds", false);
    base.relationKind("calls", false);
    entity("shop", "shop:aisle", "", "shop");
    entity("shop::Cart", "shop:basket", "shop", "Cart");
    entity("shop::milk", "shop:item", "shop", "milk");
    base.value("shop::milk", "currency", "GBP");  // a value written, which a closed field may then hold
    entity("shop::r", "shop:rule", "shop", "r");
    entity("shop::priced", "shop:definition", "shop", "priced");
    entity("shop::POL-1", "shop:policy", "shop", "POL-1");
    entity("shop::kind", "shop:definition", "shop", "kind");
    base.entity("shop::POL-2", "shop:policy", "shop");  // named somewhere, declared nowhere
    base.value("shop::POL-2", "#expected", "true");
    base.seal();
    facts = std::make_unique<r::Facts>(base, words);
    facts->index();
    names.resolved[{"Cart", "shop"}] = "shop::Cart";
    names.resolved[{"priced", "shop"}] = "shop::priced";
    names.resolved[{"POL-1", "shop"}] = "shop::POL-1";
    names.resolved[{"POL-2", "shop"}] = "shop::POL-2";
    places.read["shop::priced"] = {"/w/shop.ds", 9, 3, 9, 20};
    places.read["shop::kind"] = {"/w/shop.ds", 11, 3, 11, 20};
    r::Formula priced;
    priced.of = r::FormulaOf::Definition;
    priced.parameters = {"x"};
    priced.cases.push_back({kind("shop:item", "x")});
    formulas["shop::priced"] = priced;
  }
  void entity(const std::string& id, const std::string& k, const std::string& in, const std::string& name) {
    base.entity(id, k, in);
    base.value(id, "#name", name);
    if (!in.empty()) base.relation("contains", in, id, "");
  }
  static r::Term var(const std::string& v, const std::string& field = "", const std::string& property = "") {
    return {v, r::TermKind::Variable, field, property};
  }
  static r::Term value(const std::string& v) { return {v, r::TermKind::Value}; }
  static r::Term entityTerm(const std::string& v) { return {v, r::TermKind::Entity}; }
  static r::Literal literal(r::LiteralForm form, const std::string& name, std::vector<r::Term> terms, bool negated = false) {
    r::Literal l;
    l.form = form;
    l.name = name;
    l.terms = std::move(terms);
    l.negated = negated;
    return l;
  }
  static r::Literal kind(const std::string& k, const std::string& v) { return literal(r::LiteralForm::Kind, k, {var(v)}); }
  static r::Formula rule(const std::string& k, const std::string& v, std::vector<r::Literal> claim) {
    r::Formula out;
    out.ranges.push_back({{k}, v, "", {}});
    out.claims.push_back(std::move(claim));
    return out;
  }
  r::RuleValidator<r::Facts, f::CodeId> validator() const { return {shop, names, places, *facts, formulas, checks}; }
  static std::vector<std::string> codes(std::vector<f::Finding> found) {
    std::vector<std::string> out;
    for (const auto& x : found) out.push_back(x.code);
    return out;
  }
};

TEST_F(TestRuleValidator, AWellFormedRuleResolvesWhatItNamesAndFindsNothing) {
  auto v = validator();
  const r::Formula f = rule("shop:item", "i", {literal(r::LiteralForm::Relation, "holds", {entityTerm("Cart"), var("i")})});
  EXPECT_TRUE(v.validate("shop::r", f, resolved));
  EXPECT_EQ(resolved, (std::vector<std::pair<std::string, std::string>>{{"Cart", "shop::Cart"}}));
  EXPECT_TRUE(v.take().empty());
}

TEST_F(TestRuleValidator, AKindOrRelationTheDomainLacksIsUnknown) {
  auto v = validator();
  r::Formula f = rule("shop:coupon", "c", {literal(r::LiteralForm::Relation, "befriends", {var("c"), var("c")})});
  EXPECT_FALSE(v.validate("shop::r", f, resolved));
  const auto found = v.take();
  ASSERT_EQ(found.size(), 2u);
  EXPECT_EQ(found[0].code, "SHOP-UNKNOWN");
  EXPECT_EQ(found[0].message, "shop::r ranges over 'shop:coupon', which is no kind of the language");
  EXPECT_EQ(found[1].message, "shop::r names the relation 'befriends', which the metamodel does not declare");
  EXPECT_EQ(found[0].subject, "shop::r");
}

TEST_F(TestRuleValidator, AVariableNoPositiveLiteralBindsIsUnsafeAndToldOnce) {
  auto v = validator();
  const r::Formula f = rule("shop:item", "i", {literal(r::LiteralForm::Relation, "holds", {var("y"), var("i")}, true),
                                               literal(r::LiteralForm::NotEqual, "", {var("y"), var("i")})});
  EXPECT_FALSE(v.validate("shop::r", f, resolved));
  EXPECT_EQ(codes(v.take()), (std::vector<std::string>{"SHOP-UNSAFE"}));  // y once, not again
}

TEST_F(TestRuleValidator, AFieldOneLetterFromADeclaredOneAndAValueAClosedFieldNeverTakesAreUnknown) {
  auto v = validator();
  const r::Formula misspelt = rule("shop:item", "i", {kind("shop:item", "i"), literal(r::LiteralForm::Equal, "", {var("i", "pricee"), value("\"3\"")})});
  EXPECT_FALSE(v.validate("shop::r", misspelt, resolved));
  auto found = v.take();
  ASSERT_EQ(found.size(), 1u);
  EXPECT_EQ(found[0].message,
            "shop::r reads the field 'pricee', which no kind declares and nothing writes: it looks like a misspelling of 'price'");
  const r::Formula never = rule("shop:item", "i", {literal(r::LiteralForm::Equal, "", {var("i", "currency"), value("\"JPY\"")})});
  EXPECT_FALSE(v.validate("shop::r", never, resolved));
  found = v.take();
  ASSERT_EQ(found.size(), 1u);
  EXPECT_EQ(found[0].message, "shop::r compares i.currency with \"JPY\", which it never is");
  const r::Formula written = rule("shop:item", "i", {literal(r::LiteralForm::Equal, "", {var("i", "currency"), value("\"GBP\"")})});
  EXPECT_TRUE(v.validate("shop::r", written, resolved));  // a value the facts write can be, closed or not
  const r::Formula aKind = rule("shop:item", "i", {literal(r::LiteralForm::Equal, "", {var("i", "", "kind"), value("\"shop:basket\"")})});
  EXPECT_TRUE(v.validate("shop::r", aKind, resolved));
}

TEST_F(TestRuleValidator, HasReadsAListOrAFieldNoKindDeclares) {
  auto v = validator();
  const auto has = [](const std::string& field) {
    return rule("shop:item", "i", {literal(r::LiteralForm::Has, "", {var("i", field), value("\"a\"")})});
  };
  EXPECT_TRUE(v.validate("shop::r", has("aisles"), resolved));
  EXPECT_TRUE(v.validate("shop::r", has("colour"), resolved));  // no kind declares it: read as the facts write it
  EXPECT_FALSE(v.validate("shop::r", has("price"), resolved));
  EXPECT_FALSE(v.validate("shop::r", has("tag.x"), resolved));  // a family is declared, and no list
  const auto found = v.take();
  ASSERT_EQ(found.size(), 2u);
  EXPECT_EQ(found[0].message, "shop::r reads i.price with has, and no kind declares price a list of names");
}

TEST_F(TestRuleValidator, ADefinitionAppliedIsResolvedAndItsArityChecked) {
  auto v = validator();
  const r::Formula ok = rule("shop:item", "i", {literal(r::LiteralForm::Call, "priced", {var("i")})});
  EXPECT_TRUE(v.validate("shop::r", ok, resolved));
  EXPECT_EQ(resolved, (std::vector<std::pair<std::string, std::string>>{{"call:priced", "shop::priced"}}));
  const r::Formula two = rule("shop:item", "i", {literal(r::LiteralForm::Call, "priced", {var("i"), var("i")})});
  EXPECT_FALSE(v.validate("shop::r", two, resolved));
  auto found = v.take();
  ASSERT_EQ(found.size(), 1u);
  EXPECT_EQ(found[0].code, "SHOP-ARITY");
  EXPECT_EQ(found[0].bound, (std::vector<std::string>{"shop::priced"}));
  names.resolved.erase({"priced", "shop"});  // out of scope: told how to write it
  EXPECT_FALSE(v.validate("shop::r", ok, resolved));
  found = v.take();
  ASSERT_EQ(found.size(), 1u);
  EXPECT_EQ(found[0].message, "shop::r applies 'priced', which no definition in scope declares; it is declared as shop::priced");
}

TEST_F(TestRuleValidator, ADefinitionTakingAWordARuleReadsIsReservedAndToldWhereItIsWritten) {
  auto v = validator();
  EXPECT_TRUE(v.validate("shop::priced", formulas["shop::priced"], resolved));
  r::Formula d;
  d.of = r::FormulaOf::Definition;
  EXPECT_FALSE(v.validate("shop::kind", d, resolved));
  const auto found = v.take();
  ASSERT_EQ(found.size(), 1u);
  EXPECT_EQ(found[0].code, "SHOP-RESERVED");
  EXPECT_EQ(found[0].message, "shop::kind takes the name 'kind', which a rule reads as kind(x): name it otherwise");
  EXPECT_EQ(found[0].location.line, 11);
}

TEST_F(TestRuleValidator, ANameIntoAnUnreadSpecIsSilentAndAnUndeclaredIdentityIsTold) {
  auto v = validator();
  const r::Formula unread = rule("shop:item", "i", {literal(r::LiteralForm::Relation, "holds", {entityTerm("vendor::Shelf"), var("i")})});
  EXPECT_FALSE(v.validate("shop::r", unread, resolved));  // not decided
  EXPECT_TRUE(v.take().empty());                          // and nothing said
  const r::Formula declared = rule("shop:item", "i", {literal(r::LiteralForm::Relation, "holds", {entityTerm("POL-1"), var("i")})});
  EXPECT_TRUE(v.validate("shop::r", declared, resolved));
  const r::Formula expected = rule("shop:item", "i", {literal(r::LiteralForm::Relation, "holds", {entityTerm("POL-2"), var("i")})});
  EXPECT_FALSE(v.validate("shop::r", expected, resolved));  // shaped as an identity, and declared nowhere
  const auto found = v.take();
  ASSERT_EQ(found.size(), 1u);
  EXPECT_EQ(found[0].message, "shop::r names 'POL-2', which nothing declares");
}

TEST_F(TestRuleValidator, APatternIsCompiledOnceAndOneThatDoesNotCompileIsTold) {
  auto v = validator();
  const r::Formula good = rule("shop:item", "i", {literal(r::LiteralForm::Matches, "", {var("i", "", "name"), value("\"^m\"")})});
  EXPECT_TRUE(v.validate("shop::r", good, resolved));
  const auto patterns = v.takePatterns();
  ASSERT_EQ(patterns.size(), 1u);
  EXPECT_EQ(patterns[0].first, "\"^m\"");
  EXPECT_TRUE(v.takePatterns().empty());
  const r::Formula bad = rule("shop:item", "i", {literal(r::LiteralForm::Matches, "", {var("i", "", "name"), value("\"(\"")})});
  EXPECT_FALSE(v.validate("shop::r", bad, resolved));
  EXPECT_EQ(codes(v.take()), (std::vector<std::string>{"SHOP-PATTERN"}));
}

TEST_F(TestRuleValidator, ARelationThatNeverJoinsItsBoundKindMatchesNothing) {
  auto v = validator();
  const r::Formula f = rule("shop:item", "i", {literal(r::LiteralForm::Relation, "holds", {var("i"), var("j")})});
  v.checkVacuity("shop::r", f);  // holds leaves a shop:aisle only
  const auto found = v.take();
  ASSERT_EQ(found.size(), 1u);
  EXPECT_EQ(found[0].code, "SHOP-NEVER-JOINS");
  EXPECT_EQ(found[0].message, "shop::r writes 'i holds j', and holds never leaves shop:item (i): the literal matches nothing");
  EXPECT_TRUE(v.matchesNothing(f.claims[0]));
  EXPECT_FALSE(v.matchesNothing(f.where));
}

}  // namespace
