#include <gtest/gtest.h>

#include <string>

#include "drift/core/rules/Checks.hpp"
#include "drift/core/rules/IDomain.hpp"
#include "drift/core/rules/INames.hpp"
#include "drift/core/rules/IOutput.hpp"
#include "drift/core/rules/IPlaces.hpp"
#include "rules/ShopTool.hpp"

namespace {

namespace r = drift::core::rules;
namespace f = drift::core::finding;
namespace t = drift::core::test;

/// The rule engine's questions, asked as the validator and evaluator will ask them (DS-1201 T4), of a tool that is not
/// DriftSpec: whether a kind and a relation are the domain's (by descent on the core's kind table), whether a field's
/// value can be, whether a field is declared (a family too) and a list, whether a name lies unread, what a name resolves to and where it was read; then a broken rule, a
/// broken warning rule and a relation that never joins are told with the tool's own codes and severities, and the
/// breach and what the rule speaks of are handed back to it. Nothing in the engine's side names a word of the tool.
// @verifies VER-01671-1
TEST(TestSeams, AToolsDomainNamesPlacesChecksAndOutputAnswerTheEnginesQuestionsInTheToolsOwnWords) {
  const t::ShopDomain shop;
  t::ShopNames names;
  names.resolved[{"Cart", "shop"}] = "shop::Cart";
  t::ShopPlaces places;
  places.read["shop:R1"] = {"/work/shop/rules.ds", 4, 3, 7, 4};
  places.read["shop:R2"] = {"/work/shop/rules.ds", 9, 3, 12, 4};
  const f::Catalogue<f::CodeId> catalogue(t::shopCodes(), t::shopSeverities());
  const auto checks = t::shopChecks(catalogue);
  t::ShopOutput out;

  const r::IDomain& domain = shop;
  // validating: what the rules write is the domain's
  EXPECT_TRUE(domain.isKind("shop:item"));
  EXPECT_TRUE(domain.isKind("static"));  // a base covers every kind under it
  EXPECT_FALSE(domain.isKind("shop:coupon"));
  EXPECT_TRUE(domain.isRelation("holds"));
  EXPECT_FALSE(domain.joins("holds", "shop:checkout", false));
  ASSERT_NE(domain.values("currency"), nullptr);
  EXPECT_TRUE(domain.declares("tag.colour"));  // a family of fields
  EXPECT_FALSE(domain.declares("colour"));
  EXPECT_TRUE(domain.isList("aisles"));         // has(x.aisles, v) can hold
  EXPECT_TRUE(domain.intoUnread("vendor::Catalog"));
  EXPECT_TRUE(domain.isConstantKind("shop:policy"));  // the lifecycle trait
  const r::INames& n = names;
  EXPECT_EQ(n.resolve("Cart", "shop"), "shop::Cart");

  // telling: each place gives the tool's code and severity, placed where the tool read the subject
  const r::IPlaces& p = places;
  std::vector<f::Finding> found;
  found.push_back(checks.finding(r::RuleCode::Broken, "shop:R1 is broken for c = shop::Cart", p.of("shop:R1"), "shop:R1"));
  // shop:R2 is written with level: advisory, the domain's warning value
  found.push_back(checks.finding(r::RuleCode::BrokenWarning,
                                 "shop:R2 is broken for c = shop::Cart", p.of("shop:R2"), "shop:R2"));
  found.push_back(checks.finding(r::RuleCode::NeverMatches, "shop:R1's holds never reaches shop:checkout",
                                 p.of("shop:R1"), "shop:R1"));
  EXPECT_EQ(found[0].code, "SHOP-BROKEN");
  EXPECT_TRUE(catalogue.severityOf(found[0].severity).fails);
  EXPECT_EQ(found[1].code, "SHOP-ADVISORY-BROKEN");
  EXPECT_FALSE(catalogue.severityOf(found[1].severity).fails);
  EXPECT_EQ(found[2].code, "SHOP-NEVER-JOINS");
  EXPECT_EQ(found[1].location.endLine, 12);

  // handing back: the tool keeps what it is handed, where it keeps its model
  r::IOutput& o = out;
  o.speak("shop:R1", "shop::Cart");
  o.breach("shop:R1", {{{"c", "shop::Cart"}}, {}, p.of("shop:R1")});
  ASSERT_EQ(out.breaches.size(), 1u);
  EXPECT_EQ(out.breaches[0].second.location.file, "/work/shop/rules.ds");
  EXPECT_EQ(out.spoken.size(), 1u);
}

}  // namespace
