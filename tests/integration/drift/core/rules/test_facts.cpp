// Facts over a tool's fact base (DS-1201 T3, REQ-01665-1): the facts a rule is evaluated over, read through the words
// the tool lends, a base kind by descent, the search's surface and the extension a definition derives.
#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

#include "drift/core/facts/FactBase.hpp"
#include "drift/core/rules/Facts.hpp"
#include "drift/core/rules/FactsSurface.hpp"

namespace {

using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Perspective;
using drift::core::rules::Facts;
using drift::core::rules::FactWords;

/// A tool's fact base, written as a tool writes it, with words of its own: a shop holding an aisle, two products and
/// a service written in the aisle, a crate captured from elsewhere, an order calling the service's price.
class TestFactsOverABase : public ::testing::Test {
 protected:
  FactBase base;
  FactWords words;

  void SetUp() override {
    words.contains = "holds";
    words.captures = "borrows";
    words.calls = "invokes";
    words.name = "#label";
    words.flags = "#marks";
    words.expected = "#ghost";
    words.location = "#at";
    words.param = "#in.";
    words.arg = "#with.";
    words.flagSeparator = ';';
    for (const char* k : {"shop", "aisle", "product", "service", "order", "price"}) {
      base.kind(k, Perspective::Static, Containment::Keyed);
      for (const char* f : {"#label", "#marks", "#ghost"}) base.field(k, f, FieldClass::Semantic);
      base.field(k, "#at", FieldClass::Cosmetic);
    }
    base.field("price", "#in.0", FieldClass::Derived);
    base.field("order", "#with.0", FieldClass::Derived);
    for (const char* r : {"holds", "borrows", "invokes"}) base.relationKind(r, false);
    base.entity("s", "shop", "");
    base.entity("s/a", "aisle", "s");
    base.entity("s/a/milk", "product", "s/a");
    base.entity("s/a/eggs", "product", "s/a");
    base.entity("s/a/wrap", "service", "s/a");
    base.entity("s/a/wrap/cost", "price", "s/a/wrap");
    base.entity("s/o1", "order", "s");
    base.entity("t/crate", "aisle", "t");
    base.value("s/a/milk", "#label", "milk");
    base.value("s/a/milk", "#marks", "fresh;cold");
    base.value("s/a/wrap/cost", "#in.0", "size");
    base.value("s/o1", "#with.0", "large, gift");
    base.relation("holds", "s", "s/a", "");
    base.relation("holds", "s/a", "s/a/milk", "");
    base.relation("holds", "s/a", "s/a/eggs", "");
    base.relation("borrows", "s", "t/crate", "");
    base.relation("invokes", "s/o1", "s/a/wrap/cost", "");
    base.seal();
  }
};

/// The facts read the base through the tool's words: a base kind holds every kind under it by descent; the capture
/// is a pair of the containment and holds nothing; an entity no containment holds is in the box it was written in; a
/// call's arguments pair with its callee's parameters; the search reads them through its surface, and what a
/// definition derives is kept where the facts keep the names (REQ-01665-1).
// @verifies VER-01665-1
TEST_F(TestFactsOverABase, AToolsFactBaseIsReadAsTheFactsARuleIsEvaluatedOver) {
  static_assert(drift::core::rules::assertFactsSurface<Facts>(), "the core's facts are facts the search reads");
  Facts facts(base, words, {{"goods", {"product", "service"}}});
  facts.index();
  std::vector<std::string> goods;
  for (const std::string* g : facts.ofKind("goods")) goods.push_back(*g);
  EXPECT_EQ(goods, (std::vector<std::string>{"s/a/eggs", "s/a/milk", "s/a/wrap"}));
  std::vector<std::pair<std::string, std::string>> holds;
  facts.eachPair(facts.relationIndex("holds"), [&](const std::string* a, const std::string* b) {
    holds.emplace_back(*a, *b);
    return true;
  });
  EXPECT_EQ(holds.size(), 4u);  // three written, and the capture
  const std::string crate = "t/crate", wrap = "s/a/wrap";
  EXPECT_EQ(facts.parentOf(&crate), nullptr);
  EXPECT_EQ(*facts.parentOf(&wrap), "s/a");  // where it was written
  EXPECT_TRUE(facts.contains("s", "s/a/wrap/cost"));
  EXPECT_EQ(facts.ofKindIn("goods", "s/a").size(), 3u);
  EXPECT_TRUE(facts.flagged("s/a/milk", "cold"));
  EXPECT_EQ(facts.fieldOf("s/a/milk", "name"), "milk");
  EXPECT_EQ(facts.argsTo("s/o1"), (std::vector<std::pair<std::string, std::string>>{{"size", "large, gift"}}));
  const std::string milk = "s/a/milk";
  EXPECT_TRUE(facts.derive("fresh", {&milk}));
  ASSERT_NE(facts.derived("fresh"), nullptr);
  EXPECT_EQ(facts.derived("fresh")->row(0)[0], facts.placeOf(&milk));
}

}  // namespace
