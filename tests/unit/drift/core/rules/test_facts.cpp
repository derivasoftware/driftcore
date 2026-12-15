// Facts (DS-1201 T3): the facts a rule is evaluated over, read from any tool's fact base by the words it lends.
#include <gtest/gtest.h>

#include <regex>
#include <set>
#include <stdexcept>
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
using drift::core::rules::FactWords;
using drift::core::rules::Facts;

static_assert(drift::core::rules::assertFactsSurface<Facts>(), "the core's facts are facts the search reads");

FactWords words() {
  FactWords w;
  w.contains = "contains";
  w.captures = "captures";
  w.calls = "calls";
  w.name = "@name";
  w.flags = "@flags";
  w.expected = "@expected";
  w.location = "@location";
  w.param = "@param.";
  w.arg = "@arg.";
  w.scopeMarks = "@:";  // this tool's scopes may end with a mark that is no part of the box's name
  return w;
}

/// A small design as a tool writes it: a package p holding module m by containment, classes A and B written in m,
/// a function f written in m and held by no containment, an expected X, a capture of m by a deployment d, and a call.
class TestFacts : public ::testing::Test {
 protected:
  FactBase base;

  void SetUp() override {
    for (const char* k : {"package", "module", "class", "function", "deployment", "operation", "message"}) {
      base.kind(k, Perspective::Static, Containment::Keyed);
      for (const char* f : {"@name", "@flags", "@expected", "@location", "title"})
        base.field(k, f, f[1] == 'l' ? FieldClass::Cosmetic : FieldClass::Semantic);
    }
    base.field("operation", "params", FieldClass::Semantic);
    base.field("operation", "@param.0", FieldClass::Derived);
    base.field("operation", "@param.1", FieldClass::Derived);
    base.field("message", "@arg.0", FieldClass::Derived);
    base.field("message", "@arg.1", FieldClass::Derived);
    for (const char* r : {"contains", "captures", "uses", "calls"}) base.relationKind(r, false);
    base.entity("p", "package", "");
    base.entity("p@m", "module", "p");
    base.entity("p@m::A", "class", "p@m");
    base.entity("p@m::B", "class", "p@m");
    base.entity("p@m::f", "function", "p@m::");
    base.entity("p@m::X", "class", "p@m");
    base.entity("p@d", "deployment", "p");
    base.entity("p@m::A::put", "operation", "p@m::A");
    base.entity("p@m::B::go#1", "message", "p@m::B");
    base.value("p@m::A", "@name", "A");
    base.value("p@m::A", "@flags", "abstract,dataclass");
    base.value("p@m::A", "title", "the A");
    base.value("p@m::X", "@expected", "true");
    base.value("p@m::A::put", "params", "n: dict[str, int], k: int");
    base.value("p@m::A::put", "@param.0", "n");
    base.value("p@m::A::put", "@param.1", "k");
    base.value("p@m::B::go#1", "@arg.0", "\"a, b\"");
    base.value("p@m::B::go#1", "@arg.1", "2");
    base.relation("contains", "p", "p@m", "");
    base.relation("contains", "p@m", "p@m::A", "");
    base.relation("contains", "p@m", "p@m::B", "");
    base.relation("contains", "p@m::A", "p@m::A::put", "");
    base.relation("captures", "p@d", "p@m", "");
    base.relation("uses", "p@m::A", "p@m::B", "*");
    base.relation("uses", "p@m::A", "ext@Y", "");
    base.relation("calls", "p@m::B::go#1", "p@m::A::put", "");
    base.seal();
  }
};

/// Every key and every end of a relation is a name, once, sorted, its place its id; a text the base holds is found
/// by its text, and one it holds not is none.
TEST_F(TestFacts, EveryNameIsKeptOnceSortedItsPlaceItsId) {
  Facts facts(base, words());
  facts.index();
  const std::string a = "p@m::A", y = "ext@Y", none = "q";
  ASSERT_NE(facts.placeOf(&a), nullptr);
  EXPECT_NE(facts.placeOf(&y), nullptr);  // an end no entity declares
  EXPECT_EQ(facts.placeOf(&none), nullptr);
  EXPECT_LT(facts.idOf(&y), facts.idOf(&a));  // ids sort as the names do
  EXPECT_TRUE(facts.same(&a, facts.placeOf(&a)));
  EXPECT_THROW(facts.index(), std::logic_error);
}

/// A kind's members are its declared entities in name order, an expected one left out, and a bit says the same.
TEST_F(TestFacts, AKindHoldsItsDeclaredEntitiesInNameOrder) {
  Facts facts(base, words());
  facts.index();
  std::vector<std::string> classes;
  for (const std::string* c : facts.ofKind("class")) classes.push_back(*c);
  EXPECT_EQ(classes, (std::vector<std::string>{"p@m::A", "p@m::B"}));
  EXPECT_TRUE(facts.isOfKind("p@m::A", "class"));
  EXPECT_FALSE(facts.isOfKind("p@m::X", "class"));
  EXPECT_FALSE(facts.isOfKind("p@m::f", "class"));
  EXPECT_EQ(facts.kindIndex("enum"), -1);
  EXPECT_TRUE(facts.ofKind("enum").empty());
}

/// With the base kinds lent, a base holds the entities of every kind under it, merged in name order, and gets an index
/// though no entity is of it directly; a kind under it answers as before.
TEST_F(TestFacts, ABaseKindHoldsTheEntitiesOfEveryKindUnderIt) {
  Facts facts(base, words(), {{"callable", {"function", "operation"}}, {"type", {"class"}}});
  facts.index();
  std::vector<std::string> callables;
  for (const std::string* c : facts.ofKind("callable")) callables.push_back(*c);
  EXPECT_EQ(callables, (std::vector<std::string>{"p@m::A::put", "p@m::f"}));
  EXPECT_NE(facts.kindIndex("callable"), -1);
  EXPECT_TRUE(facts.isOfKind("p@m::f", "callable"));
  EXPECT_FALSE(facts.isOfKind("p@m::A", "callable"));
  EXPECT_EQ(facts.ofKind("type").size(), 2u);
  EXPECT_EQ(facts.ofKind("function").size(), 1u);
}

/// A relation is read both ways in the order stated; a capture is one of contains' pairs to a rule, and no relation
/// of its own.
TEST_F(TestFacts, ARelationIsReadBothWaysAndACaptureIsContains) {
  Facts facts(base, words());
  facts.index();
  const int uses = facts.relationIndex("uses");
  const std::string a = "p@m::A", m = "p@m";
  std::vector<std::string> targets;
  facts.eachTarget(uses, &a, [&](const std::string* to) {
    targets.push_back(*to);
    return true;
  });
  EXPECT_EQ(targets, (std::vector<std::string>{"p@m::B", "ext@Y"}));
  EXPECT_EQ(facts.pairs(uses), 2u);
  EXPECT_EQ(facts.relationIndex("captures"), -1);
  std::vector<std::string> holders;
  facts.eachSource(facts.relationIndex("contains"), &m, [&](const std::string* from) {
    holders.push_back(*from);
    return true;
  });
  EXPECT_EQ(holders, (std::vector<std::string>{"p", "p@d"}));
  std::size_t pairs = 0;
  facts.eachPair(facts.relationIndex("contains"), [&](const std::string*, const std::string*) { return ++pairs < 2; });
  EXPECT_EQ(pairs, 2u);  // stopped when asked
}

/// What holds what is the containment, a capture holding nothing; an entity no containment holds is held by the
/// parent it was written in; what each holds at any depth is counted.
TEST_F(TestFacts, TheTreeIsTheContainmentElseWhereAnEntityWasWritten) {
  Facts facts(base, words());
  facts.index();
  const std::string m = "p@m", f = "p@m::f", put = "p@m::A::put", p = "p";
  ASSERT_NE(facts.parentOf(&m), nullptr);
  EXPECT_EQ(*facts.parentOf(&m), "p");  // contains, not the capture
  EXPECT_EQ(facts.parentOf(&f), nullptr);  // written in "p@m::", which the base holds not
  EXPECT_EQ(*facts.parentOf(&put), "p@m::A");
  std::vector<std::string> children;
  facts.eachChild(&p, [&](const std::string* c) {
    children.push_back(*c);
    return true;
  });
  EXPECT_EQ(children, (std::vector<std::string>{"p@m", "p@d"}));  // contains first, then where written
  EXPECT_EQ(facts.heldCount(&p), 6u);
  EXPECT_TRUE(facts.contains("p", "p@m::A::put"));
  EXPECT_TRUE(facts.contains("p@m", "p@m::f"));  // the box it was written in, less the marks lent (DS-268)
  EXPECT_FALSE(facts.contains("p@d", "p@m"));
  FactWords plain = words();
  plain.scopeMarks.clear();  // a tool that lends no marks: its scope is the box's name as written
  Facts unmarked(base, plain);
  unmarked.index();
  EXPECT_FALSE(unmarked.contains("p@m", "p@m::f"));
}

/// A loop of containment keeps the first holder and refuses what would close the loop.
TEST(TestFactsLoop, ALoopOfContainmentIsRefused) {
  FactBase base;
  base.kind("box", Perspective::Static, Containment::Keyed);
  base.relationKind("contains", false);
  base.entity("a", "box", "");
  base.entity("b", "box", "");
  base.relation("contains", "a", "b", "");
  base.relation("contains", "b", "a", "");
  base.seal();
  Facts facts(base, words());
  facts.index();
  const std::string a = "a", b = "b";
  EXPECT_EQ(facts.parentOf(&a), nullptr);
  EXPECT_EQ(*facts.parentOf(&b), "a");
}

/// The entities of a kind inside a box, by containment or where written, in ofKind's order.
TEST_F(TestFacts, OfKindInKeepsTheEntitiesOfAKindABoxHolds) {
  Facts facts(base, words());
  facts.index();
  EXPECT_EQ(facts.ofKindIn("class", "p@m").size(), 2u);
  EXPECT_EQ(facts.ofKindIn("function", "p@m").size(), 1u);
  EXPECT_TRUE(facts.ofKindIn("class", "p@d").empty());
  std::vector<std::string> ranged;
  drift::core::rules::Range range;
  range.kinds = {"function", "class"};
  facts.eachRanged(range, "p@m", [&](const std::string* e) { ranged.push_back(*e); });
  EXPECT_EQ(ranged, (std::vector<std::string>{"p@m::f", "p@m::A", "p@m::B"}));  // each kind in the order written
}

/// A field, a property and a flag as a rule reads them: the tool's own words are no fields.
TEST_F(TestFacts, AFieldAPropertyAndAFlagAreReadAsARuleWritesThem) {
  Facts facts(base, words());
  facts.index();
  EXPECT_EQ(facts.fieldOf("p@m::A", "title"), "the A");
  EXPECT_EQ(facts.fieldOf("p@m::A", "name"), "A");
  EXPECT_EQ(facts.fieldOf("p@m::A", "id"), "p@m::A");
  EXPECT_EQ(facts.fieldOf("p@m::A", "@flags"), "");
  EXPECT_EQ(facts.fieldOf("q", "title"), "");
  EXPECT_EQ(facts.propertyOf("p@m::A", "kind"), "class");
  EXPECT_EQ(facts.propertyOf("p@m::A", "id"), "p@m::A");
  EXPECT_TRUE(facts.flagged("p@m::A", "dataclass"));
  EXPECT_FALSE(facts.flagged("p@m::A", "data"));
  EXPECT_EQ(facts.scopeOf("p@m::f"), "p@m::");
  EXPECT_TRUE(facts.declared("p@m::A"));
  EXPECT_FALSE(facts.declared("p@m::X"));
  EXPECT_TRUE(facts.written("title"));
  EXPECT_TRUE(facts.written("title", "the A"));
  EXPECT_FALSE(facts.written("@name"));
  EXPECT_FALSE(facts.written("@param.0"));
  EXPECT_EQ(facts.writtenFields(), (std::set<std::string>{"params", "title"}));
}

/// A call's arguments with the parameters of what it calls, by position, a comma inside an item cutting none.
TEST_F(TestFacts, ACallsArgumentsArePairedWithItsCalleesParameters) {
  Facts facts(base, words());
  facts.index();
  EXPECT_EQ(facts.argsTo("p@m::B::go#1"),
            (std::vector<std::pair<std::string, std::string>>{{"n", "\"a, b\""}, {"k", "2"}}));
  EXPECT_TRUE(facts.argsTo("p@m::A").empty());
}

/// What holds and what was not read are the evaluator's answers, refused while it gave none.
TEST_F(TestFacts, HoldsAndIntoUnreadAreTheEvaluatorsAnswers) {
  Facts facts(base, words());
  facts.index();
  EXPECT_THROW(facts.holds("R"), std::logic_error);
  EXPECT_THROW(facts.intoUnread("x"), std::logic_error);
  facts.callbacks({[](const std::string& rule) { return rule == "R"; }, [](const std::string&) { return true; }});
  EXPECT_TRUE(facts.holds("R"));
  EXPECT_FALSE(facts.holds("S"));
  EXPECT_TRUE(facts.intoUnread("x"));
}

/// What the evaluator records and derives is kept where the facts keep the names, and refused while a solve reads.
TEST_F(TestFacts, TheFactsGrowOnlyBetweenSolves) {
  Facts facts(base, words());
  facts.index();
  facts.record("R", "A", "p@m::A");
  const std::string a = "p@m::A";
  EXPECT_EQ(facts.constantOf("R", "A"), facts.placeOf(&a));
  EXPECT_EQ(drift::core::rules::definitionOf(facts, "R", "d"), "");
  const std::string other = "elsewhere";
  EXPECT_TRUE(facts.derive("D", {&a, &other}));
  EXPECT_FALSE(facts.derive("D", {&a, &other}));
  ASSERT_NE(facts.derived("D"), nullptr);
  EXPECT_EQ(facts.derived("D")->size(), 1u);
  facts.reading();
  EXPECT_THROW(facts.record("R", "B", "p@m::B"), std::logic_error);
  facts.done();
  facts.learn("R", "x.*", std::regex("x.*"));
  EXPECT_NE(facts.patternOf("R", "x.*"), nullptr);
}

/// An unsealed base is refused.
TEST(TestFactsUnsealed, AnUnsealedBaseIsRefused) {
  FactBase base;
  Facts facts(base, words());
  EXPECT_THROW(facts.index(), std::logic_error);
}

}  // namespace
