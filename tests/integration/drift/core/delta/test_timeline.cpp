// @verifies VER-01314-1
#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "drift/core/delta/Happened.hpp"
#include "drift/core/delta/History.hpp"
#include "drift/core/delta/IMatchHints.hpp"
#include "drift/core/delta/Ladder.hpp"
#include "drift/core/delta/Patch.hpp"
#include "drift/core/delta/Print.hpp"
#include "drift/core/delta/Timeline.hpp"
#include "drift/core/emit/JsonSink.hpp"
#include "drift/core/exec/ExecutorFactory.hpp"
#include "drift/core/facts/FactBase.hpp"
#include "drift/core/memory/Strings.hpp"

namespace {

using drift::core::delta::Happened;
using drift::core::delta::History;
using drift::core::delta::IMatchHints;
using drift::core::delta::Ladder;
using drift::core::delta::ModelDelta;
using drift::core::delta::Patch;
using drift::core::delta::Print;
using drift::core::delta::Timeline;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Frame;
using drift::core::facts::Perspective;
using drift::core::memory::Strings;

/// Everything a version holds, in the order it holds it where order is kept (words, entities, fields) and sorted
/// where it is a multiset (relations, findings), as one text to compare.
std::string dump(const FactBase& facts) {
  std::string out;
  for (std::uint32_t k = 0; k < facts.kinds(); ++k)
    out += "kind " + std::string(facts.kindName(k)) + " " + std::to_string(static_cast<int>(facts.perspectiveOf(k))) +
           std::to_string(static_cast<int>(facts.childrenOf(k))) + "\n";
  for (std::uint32_t r = 0; r < facts.relationKinds(); ++r)
    out += "relation kind " + std::string(facts.relationKindName(r)) + (facts.derived(r) ? " derived\n" : "\n");
  for (std::uint32_t f = 0; f < facts.fields(); ++f)
    out += "field " + std::string(facts.kindName(facts.fieldKindOf(f))) + "." + std::string(facts.fieldName(f)) + " " +
           std::to_string(static_cast<int>(facts.classOf(f))) + "\n";
  for (std::uint32_t e = 0; e < facts.entities(); ++e) {
    out += "entity " + std::string(facts.key(e)) + " " + std::string(facts.kindName(facts.kindOf(e))) + " in " +
           std::string(facts.parentKey(e)) + ":";
    for (const auto& [field, text] : facts.values(e)) out += " " + std::string(facts.fieldName(field)) + "=" + std::string(text);
    out += "\n";
  }
  std::vector<std::string> many;
  for (std::uint32_t r = 0; r < facts.relations(); ++r)
    many.push_back("relation " + std::string(facts.relationKindName(facts.relationKindOf(r))) + " " +
                   std::string(facts.from(r)) + " " + std::string(facts.to(r)) + " " + std::string(facts.qualifier(r)));
  for (std::uint32_t f = 0; f < facts.findings(); ++f) {
    std::string finding = "finding " + std::string(facts.code(f)) + " " + std::string(facts.severity(f)) + " " +
                          std::string(facts.subject(f)) + " " + std::string(facts.message(f)) + " at " +
                          std::string(facts.place(f)) + " binds";
    for (const auto key : facts.boundKeys(f)) finding += " " + std::string(key);
    many.push_back(finding);
  }
  std::sort(many.begin(), many.end());
  for (const std::string& line : many) out += line + "\n";
  const Frame& frame = facts.frame();
  out += "frame " + frame.tool + " " + frame.engine + " " + frame.revision;
  for (const std::string& root : frame.roots) out += " " + root;
  return out + "\n";
}

/// A delta as its JSON, to compare two.
std::string json(const ModelDelta& delta) {
  drift::core::emit::JsonSink sink(false);
  delta.emit(sink);
  sink.described("model delta");
  return sink.result();
}

void declare(FactBase& facts) {
  facts.kind("package", Perspective::Static, Containment::Keyed);
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.kind("sequence", Perspective::Dynamic, Containment::Ordered);
  facts.kind("step", Perspective::Dynamic, Containment::Keyed);
  facts.relationKind("uses", true);
  facts.relationKind("depends", false);
  facts.field("class", "title", FieldClass::Prose);
  facts.field("class", "stereotype", FieldClass::Semantic);
  facts.field("class", "at", FieldClass::Cosmetic);
  facts.field("step", "call", FieldClass::Semantic);
}

/// The earlier version: a package of four classes, a sequence of three steps, relations and findings.
FactBase earlier() {
  FactBase facts;
  declare(facts);
  facts.entity("p", "package", "");
  for (const char* name : {"A", "B", "C", "D"}) {
    const std::string key = std::string("p::") + name;
    facts.entity(key, "class", "p");
    facts.value(key, "title", std::string("the ") + name);
    facts.value(key, "at", std::string("p.ds:") + name);
  }
  facts.entity("p::run", "sequence", "p");
  for (const char* step : {"one", "two", "three"}) {
    const std::string key = std::string("p::run#") + step;
    facts.entity(key, "step", "p::run");
    facts.value(key, "call", step);
  }
  facts.relation("uses", "p::A", "p::B", "");
  facts.relation("uses", "p::A", "p::B", "");
  facts.relation("depends", "p::C", "p::D", "1..*");
  facts.finding("W-X", "warning", "p::C", {"p::C"}, "C is loose", "p.ds:3");
  facts.frame(Frame{"ds", "0.3.54", "r1", {"design"}});
  facts.seal();
  return facts;
}

/// The later version: B retitled, C moved, D gone, E added after A, the sequence's steps reordered, one of the two uses
/// gone, a depends added, the finding gone and another, and another engine.
FactBase later() {
  FactBase facts;
  declare(facts);
  facts.entity("p", "package", "");
  const auto aClass = [&facts](const std::string& key, const std::string& title, const std::string& at) {
    facts.entity(key, "class", "p");
    facts.value(key, "title", title);
    facts.value(key, "at", at);
  };
  aClass("p::A", "the A", "p.ds:A");
  aClass("p::E", "the E", "p.ds:E");
  aClass("p::B", "the B, retitled", "p.ds:B");
  aClass("p::C", "the C", "q.ds:C");
  facts.entity("p::run", "sequence", "p");
  for (const char* step : {"two", "one", "three"}) {
    const std::string key = std::string("p::run#") + step;
    facts.entity(key, "step", "p::run");
    facts.value(key, "call", step);
  }
  facts.relation("uses", "p::A", "p::B", "");
  facts.relation("depends", "p::C", "p::D", "1..*");
  facts.relation("depends", "p::E", "p::A", "");
  facts.finding("W-Y", "error", "", {"p::E", "p::A"}, "E and A", "");
  facts.frame(Frame{"ds", "0.3.55", "r2", {"design"}});
  facts.seal();
  return facts;
}

/// The keys of an entity's children, in the order the base holds them.
std::vector<std::string> childrenOf(const FactBase& facts, const std::string& key) {
  std::vector<std::string> out;
  for (const std::uint32_t child : facts.children(facts.entityOf(key))) out.emplace_back(facts.key(child));
  return out;
}

/// A version with only B's title as given, to build timelines from.
FactBase withTitle(const std::string& title) {
  FactBase facts;
  declare(facts);
  facts.entity("p", "package", "");
  facts.entity("p::B", "class", "p");
  facts.value("p::B", "title", title);
  facts.value("p::B", "at", "p.ds:1");
  facts.seal();
  return facts;
}

// @verifies VER-01309-1
TEST(TestTimeline, APatchAppliedToAVersionGivesTheNextOne) {
  const FactBase before = earlier();
  const FactBase after = later();
  Strings names;
  const Patch patch = Patch::of(before, after, names);
  FactBase next;
  patch.apply(before, names, next);
  EXPECT_EQ(dump(next), dump(after));
  EXPECT_EQ(json(Print::diff(Print(next), Print(after))), json(ModelDelta{}));

  const Patch none = Patch::of(after, after, names);
  EXPECT_TRUE(none.empty());
  FactBase again;
  none.apply(after, names, again);
  EXPECT_EQ(dump(again), dump(after));

  FactBase first;
  FactBase nothing;
  nothing.seal();
  Patch::of(nothing, before, names).apply(nothing, names, first);
  EXPECT_EQ(dump(first), dump(before));
}

// @verifies VER-01309-1
TEST(TestTimeline, AnOrderedKindsChildrenComeAsTheNextWritesThem) {
  const FactBase before = earlier();
  const FactBase after = later();
  Strings names;
  FactBase next;
  Patch::of(before, after, names).apply(before, names, next);
  EXPECT_EQ(childrenOf(next, "p::run"), (std::vector<std::string>{"p::run#two", "p::run#one", "p::run#three"}));
  EXPECT_EQ(childrenOf(next, "p"), childrenOf(after, "p"));
}

// @verifies VER-01310-1
TEST(TestTimeline, BetweenTwoVersionsIsTheDeltaOfTheTwoWholeOnes) {
  Timeline timeline;
  timeline.append("r0", withTitle("one"));
  timeline.append("r1", earlier());
  timeline.append("r2", withTitle("two"));
  timeline.append("r3", later());
  const auto between = timeline.between(1, 3);
  EXPECT_TRUE(between.direct);
  EXPECT_EQ(json(between.delta), json(Print::diff(Print(earlier()), Print(later()))));
  EXPECT_EQ(json(timeline.between(3, 1).delta), json(Print::diff(Print(later()), Print(earlier()))));
  EXPECT_EQ(dump(timeline.at(2)), dump(withTitle("two")));
}

// @verifies VER-01311-1
TEST(TestTimeline, AKeysHistoryNamesEachStepThatTouchedIt) {
  Timeline timeline;
  timeline.append("r0", withTitle("one"));  // B added
  timeline.append("r1", earlier());         // B retitled; A, C, D added
  timeline.append("r2", later());           // B retitled again; C moved; D removed
  timeline.append("r3", withTitle("the B, retitled"));  // C removed; B only moved
  timeline.append("r4", earlier());                     // C back; B retitled

  const History b = timeline.history("p::B");
  EXPECT_TRUE(b.composed);
  ASSERT_EQ(b.events.size(), 5u);
  EXPECT_EQ(b.events[0].happened, Happened::Added);
  EXPECT_EQ(b.events[0].revision, "r0");
  EXPECT_EQ(b.events[1].happened, Happened::Changed);
  EXPECT_EQ(b.events[1].fields, std::vector<std::string>{"title"});  // and moved: a change says the change
  EXPECT_EQ(b.events[2].step, 2u);
  EXPECT_EQ(b.events[2].fields, std::vector<std::string>{"title"});
  EXPECT_EQ(b.events[3].happened, Happened::Moved);
  EXPECT_TRUE(b.events[3].fields.empty());
  EXPECT_EQ(b.events[4].revision, "r4");

  const History c = timeline.history("p::C");
  ASSERT_EQ(c.events.size(), 4u);
  EXPECT_EQ(c.events[0].happened, Happened::Added);
  EXPECT_EQ(c.events[1].happened, Happened::Moved);
  EXPECT_EQ(c.events[1].revision, "r2");
  EXPECT_EQ(c.events[2].happened, Happened::Removed);
  EXPECT_EQ(c.events[2].revision, "r3");
  EXPECT_EQ(c.events[3].happened, Happened::Added);
  EXPECT_EQ(c.events[3].revision, "r4");

  EXPECT_TRUE(timeline.history("p::nowhere").events.empty());
}

// @verifies VER-01312-1
TEST(TestTimeline, AVersionEqualToTheLastAddsNoStep) {
  Timeline timeline;
  EXPECT_TRUE(timeline.append("r0", withTitle("one")));
  EXPECT_FALSE(timeline.append("r0-again", withTitle("one")));
  EXPECT_EQ(timeline.steps(), 1u);
  EXPECT_EQ(timeline.stepOf("r0-again"), 0u);
  EXPECT_EQ(timeline.revisions(0), (std::vector<std::string>{"r0", "r0-again"}));
  EXPECT_TRUE(timeline.append("r1", withTitle("two")));
  EXPECT_EQ(timeline.steps(), 2u);
  const History b = timeline.history("p::B");
  ASSERT_EQ(b.events.size(), 2u);
  EXPECT_EQ(b.events[1].revision, "r1");
  EXPECT_EQ(timeline.stepOf("r9"), Timeline::none());
}

/// Version n of a generated history: 6,500 classes in 65 packages, five fields each; version n adds a class, retitles
/// five and moves two, so each step writes eight.
FactBase generated(std::uint32_t n) {
  FactBase facts;
  declare(facts);
  for (std::uint32_t p = 0; p < 65; ++p) facts.entity("pkg" + std::to_string(p), "package", "");
  const auto lastChange = [n](std::uint32_t e, std::uint32_t every) {
    // the last version up to n that touched e: e is touched by versions v with v % every == e % every
    const std::uint32_t phase = e % every;
    return n < phase ? 0u : n - (n - phase) % every;
  };
  for (std::uint32_t e = 0; e < 6500 + n; ++e) {
    const std::string key = "pkg" + std::to_string(e % 65) + "::Class" + std::to_string(e);
    const std::uint32_t row = facts.entity(key, "class", "pkg" + std::to_string(e % 65));
    const std::uint32_t kind = facts.kindOf(row);
    facts.value(row, facts.fieldOf(kind, "title"),
                "The class " + std::to_string(e) + ", revised in " + std::to_string(lastChange(e, 1300)));
    facts.value(row, facts.fieldOf(kind, "stereotype"), e % 3 == 0 ? "service" : "entity");
    facts.value(row, facts.fieldOf(kind, "at"), "design/pkg" + std::to_string(e % 65) + ".ds:" +
                                                    std::to_string(e / 65 + lastChange(e, 3250)));
  }
  facts.seal();
  return facts;
}

// @verifies VER-01313-1
TEST(TestTimeline, ATimelineOf333VersionsHoldsUnderTenMegabytes) {
  Timeline timeline;
  for (std::uint32_t n = 0; n < 333; ++n) timeline.append("r" + std::to_string(n), generated(n));
  EXPECT_EQ(timeline.steps(), 333u);
  EXPECT_LT(timeline.bytes(), 10u * 1000u * 1000u);
  EXPECT_EQ(json(timeline.between(331, 332).delta), json(Print::diff(Print(generated(331)), Print(generated(332)))));
}

/// A language's hints: a key's name is its last "::" segment, and a requirement's lineage is its key without the
/// revision, so REQ-00004-1 and REQ-00004-2 are one requirement revised.
class LineageHints : public IMatchHints {
 public:
  std::string name(std::string_view key, std::string_view) const override {
    const auto at = key.rfind("::");
    return std::string(at == std::string_view::npos ? key : key.substr(at + 2));
  }
  std::string lineage(std::string_view key, std::string_view kind) const override {
    return kind == "requirement" ? std::string(key.substr(0, key.rfind('-'))) : std::string();
  }
  bool related(std::string_view a, std::string_view b) const override { return a == b; }
};

/// A version of a requirement and a class with two methods, under the keys and texts given.
FactBase revised(const std::string& requirement, const std::string& text, const std::string& status,
                 const std::string& cart) {
  FactBase facts;
  facts.kind("package", Perspective::Static, Containment::Keyed);
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.kind("method", Perspective::Static, Containment::Keyed);
  facts.kind("requirement", Perspective::Logic, Containment::Keyed);
  facts.field("requirement", "text", FieldClass::Semantic);
  facts.field("requirement", "status", FieldClass::Semantic);
  facts.field("method", "signature", FieldClass::Semantic);
  facts.entity("shop", "package", "");
  facts.entity(requirement, "requirement", "shop");
  facts.value(requirement, "text", text);
  facts.value(requirement, "status", status);
  facts.entity(cart, "class", "shop");
  for (const char* name : {"add", "total"}) {
    facts.entity(cart + "::" + name, "method", cart);
    facts.value(cart + "::" + name, "signature", std::string("(") + name + ")");
  }
  facts.seal();
  return facts;
}

TEST(TestTimeline, AKeysHistoryGoesOnUnderTheKeyTheLadderPairsItWith) {
  const LineageHints hints;
  const auto executor = drift::core::exec::ExecutorFactory::of(1);
  const Ladder ladder(*executor, hints);
  Timeline timeline(ladder);
  timeline.append("r0", revised("shop::REQ-00004-1", "The cart shall total", "draft", "shop::Cart"));
  timeline.append("r1", revised("shop::REQ-00004-1", "The cart shall total its lines", "draft", "shop::Cart"));
  timeline.append("r2", revised("shop::REQ-00004-1", "The cart shall total its lines", "approved", "shop::Cart"));
  timeline.append("r3", revised("shop::REQ-00004-2", "The cart shall total its lines, taxed", "draft", "shop::Basket"));

  for (const char* key : {"shop::REQ-00004-1", "shop::REQ-00004-2"}) {  // either key tells the one history
    const History history = timeline.history(key);
    ASSERT_EQ(history.events.size(), 4u) << key;
    EXPECT_EQ(history.events[0].happened, Happened::Added);
    EXPECT_EQ(history.events[1].fields, std::vector<std::string>{"text"});
    EXPECT_EQ(history.events[2].fields, std::vector<std::string>{"status"});
    const auto& revision = history.events[3];
    EXPECT_EQ(revision.happened, Happened::Matched);
    EXPECT_EQ(revision.revision, "r3");
    EXPECT_EQ(revision.key, "shop::REQ-00004-2");
    EXPECT_EQ(revision.rule, "lineage");
    EXPECT_EQ(revision.fields, (std::vector<std::string>{"status", "text"}));
    EXPECT_EQ(history.events[1].key, "shop::REQ-00004-1");
  }

  const History cart = timeline.history("shop::Basket");
  ASSERT_EQ(cart.events.size(), 2u);
  EXPECT_EQ(cart.events[1].happened, Happened::Matched);
  EXPECT_EQ(cart.events[1].rule, "content");
  EXPECT_FALSE(cart.events[1].proposed);
  EXPECT_TRUE(cart.events[1].fields.empty());

  Timeline asWritten;  // with no ladder, the old key ends and the new one begins
  asWritten.append("r2", revised("shop::REQ-00004-1", "t", "approved", "shop::Cart"));
  asWritten.append("r3", revised("shop::REQ-00004-2", "t", "approved", "shop::Cart"));
  EXPECT_EQ(asWritten.history("shop::REQ-00004-1").events.back().happened, Happened::Removed);
}

/// The pairs a step hands out are the ladder's between the last version and this one, so a caller reading the step
/// does not match the two again (DS-1279); none for the first version, for one equal to the last, or with no ladder.
TEST(TestTimeline, AStepHandsOutTheLaddersPairsOfItsTwoVersions) {
  const LineageHints hints;
  const auto executor = drift::core::exec::ExecutorFactory::of(1);
  const Ladder ladder(*executor, hints);
  const auto written = [](const drift::core::delta::Correspondence& pairs) {
    drift::core::emit::JsonSink sink(false);
    pairs.emit(sink);
    return sink.result();
  };
  Timeline timeline(ladder);
  std::optional<drift::core::delta::Correspondence> pairs;
  EXPECT_TRUE(timeline.append("r0", revised("shop::REQ-00004-1", "The cart shall total", "draft", "shop::Cart"), pairs));
  EXPECT_FALSE(pairs.has_value());  // the first version: nothing before it
  EXPECT_TRUE(timeline.append("r1", revised("shop::REQ-00004-2", "The cart shall total, taxed", "draft", "shop::Basket"), pairs));
  ASSERT_TRUE(pairs.has_value());
  const auto asked = ladder.match(revised("shop::REQ-00004-1", "The cart shall total", "draft", "shop::Cart"),
                                  revised("shop::REQ-00004-2", "The cart shall total, taxed", "draft", "shop::Basket"));
  EXPECT_EQ(written(*pairs), written(asked));
  EXPECT_EQ(pairs->afterOf("shop::REQ-00004-1"), std::optional<std::string_view>("shop::REQ-00004-2"));
  EXPECT_FALSE(timeline.append("r2", revised("shop::REQ-00004-2", "The cart shall total, taxed", "draft", "shop::Basket"), pairs));
  EXPECT_FALSE(pairs.has_value());  // equal to the last: no step, no pairs

  Timeline asWritten;  // no ladder: a step, and no pairs
  asWritten.append("r0", revised("shop::REQ-00004-1", "t", "draft", "shop::Cart"), pairs);
  EXPECT_TRUE(asWritten.append("r1", revised("shop::REQ-00004-2", "t", "draft", "shop::Cart"), pairs));
  EXPECT_FALSE(pairs.has_value());
}

/// Version n of a churning model: three packages; the classes 0 to 39 + n, but those with e % 7 == n % 7, so each step
/// removes some classes and writes others again; each class with e % 3 methods, and the class's title naming n % 5.
FactBase churning(std::uint32_t n) {
  FactBase facts;
  facts.kind("package", Perspective::Static, Containment::Keyed);
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.kind("method", Perspective::Static, Containment::Keyed);
  facts.field("class", "title", FieldClass::Prose);
  for (std::uint32_t p = 0; p < 3; ++p) facts.entity("pkg" + std::to_string(p), "package", "");
  for (std::uint32_t e = 0; e < 40 + n; ++e) {
    if (e % 7 == n % 7) continue;
    const std::string key = "pkg" + std::to_string(e % 3) + "::Class" + std::to_string(e);
    facts.entity(key, "class", "pkg" + std::to_string(e % 3));
    facts.value(key, "title", "class " + std::to_string(e) + (e % 5 == n % 5 ? ", touched" : ""));
    for (std::uint32_t m = 0; m < e % 3; ++m) facts.entity(key + "::m" + std::to_string(m), "method", key);
  }
  facts.seal();
  return facts;
}

/// A timeline handed the caller's sides (DS-1280), each version's side held until the next step, as a line's walk holds
/// the version before, is the timeline handed the facts: the same pairs at every step, the same lives, the same delta
/// between any two steps; a version equal to the last keeps the side the caller held. Sides handed to a timeline with no
/// ladder, or none for the last version after the first, are refused.
TEST(TestTimeline, ATimelineHandedTheCallersSidesIsTheTimelineHandedTheFacts) {
  const LineageHints hints;
  const auto executor = drift::core::exec::ExecutorFactory::of(1);
  const Ladder ladder(*executor, hints);
  const auto written = [](const drift::core::delta::Correspondence& pairs) {
    drift::core::emit::JsonSink sink(false);
    pairs.emit(sink);
    return sink.result();
  };
  Timeline byFacts(ladder);
  Timeline bySides(ladder);
  std::unique_ptr<FactBase> heldFacts;  // the version before, as the caller holds it
  std::unique_ptr<drift::core::delta::LadderSide> heldSide;
  const std::vector<std::uint32_t> versions{0, 1, 2, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};  // 2 twice: no step
  for (std::size_t i = 0; i < versions.size(); ++i) {
    const std::string revision = "r" + std::to_string(i);
    std::optional<drift::core::delta::Correspondence> one;
    std::optional<drift::core::delta::Correspondence> two;
    const bool stepped = byFacts.append(revision, churning(versions[i]), one);
    auto facts = std::make_unique<FactBase>(churning(versions[i]));
    auto side = ladder.side(*facts, drift::core::delta::Side::After);
    EXPECT_EQ(bySides.append(revision, heldSide.get(), *side, two), stepped) << revision;
    ASSERT_EQ(one.has_value(), two.has_value()) << revision;
    if (one) EXPECT_EQ(written(*one), written(*two)) << revision;
    if (stepped) {  // the side first: it reads the facts it replaces until it goes
      heldSide = std::move(side);
      heldFacts = std::move(facts);
    }
  }
  ASSERT_EQ(bySides.steps(), byFacts.steps());
  const auto livesOf = [](const Timeline& timeline) {
    drift::core::emit::JsonSink sink(false);
    timeline.lives({"package", "class"}).write(sink);
    return sink.result();
  };
  EXPECT_EQ(livesOf(bySides), livesOf(byFacts));
  EXPECT_EQ(json(bySides.between(0, bySides.steps() - 1).delta), json(byFacts.between(0, byFacts.steps() - 1).delta));
  EXPECT_EQ(bySides.revisions(2), byFacts.revisions(2));

  std::optional<drift::core::delta::Correspondence> pairs;
  Timeline noLadder;
  const auto first = ladder.side(*heldFacts, drift::core::delta::Side::After);
  EXPECT_THROW(noLadder.append("r0", nullptr, *first, pairs), std::invalid_argument);
  EXPECT_THROW(bySides.append("r99", nullptr, *first, pairs), std::invalid_argument);
}

// @verifies VER-01317-2
TEST(TestTimeline, ABoxesLivesMatchEveryVersionWrittenWhole) {
  Timeline timeline;
  for (std::uint32_t n = 0; n < 30; ++n) timeline.append("r" + std::to_string(n), churning(n));
  const auto lives = timeline.lives({"package", "class"});
  ASSERT_EQ(lives.steps(), timeline.steps());
  for (std::uint32_t step = 0; step < timeline.steps(); ++step) {
    const FactBase version = timeline.at(step);
    std::vector<std::string> held, alive;
    for (std::uint32_t e = 0; e < version.entities(); ++e)
      if (version.kindName(version.kindOf(e)) != "method") held.emplace_back(version.key(e));
    for (std::uint32_t box = 0; box < lives.boxes(); ++box)
      if (lives.aliveAt(box, step)) alive.emplace_back(lives.key(box));
    std::sort(held.begin(), held.end());
    std::sort(alive.begin(), alive.end());
    EXPECT_EQ(alive, held) << "step " << step;
  }
  for (std::uint32_t box = 0; box < lives.boxes(); ++box)
    if (lives.key(box) == "pkg2::Class5") {  // two methods, plus one
      EXPECT_EQ(lives.weight(box), 3u);
      EXPECT_EQ(lives.kind(box), "class");
      EXPECT_EQ(lives.key(lives.parent(box)), "pkg2");
    }

  const LineageHints hints;
  const auto executor = drift::core::exec::ExecutorFactory::of(1);
  const Ladder ladder(*executor, hints);
  Timeline renamed(ladder);
  renamed.append("r0", revised("shop::REQ-00004-1", "The cart shall total", "draft", "shop::Cart"));
  renamed.append("r1", revised("shop::REQ-00004-1", "The cart shall total", "draft", "shop::Basket"));
  const auto boxes = renamed.lives({"package", "class"});
  ASSERT_EQ(boxes.boxes(), 2u);  // shop, and Cart that became Basket
  EXPECT_EQ(boxes.key(1), "shop::Basket");
  EXPECT_TRUE(boxes.aliveAt(1, 0) && boxes.aliveAt(1, 1));
}

/// A box renamed twice under the ladder says what it was and at which step: each earlier key with the step that
/// renamed it, written as `was` in the record, and a box never renamed writes no `was` (DS-1082).
// @verifies VER-01511-1
TEST(TestTimeline, ARenamedBoxSaysWhatItWasAndWhen) {
  const LineageHints hints;
  const auto executor = drift::core::exec::ExecutorFactory::of(1);
  const Ladder ladder(*executor, hints);
  Timeline timeline(ladder);
  timeline.append("r0", revised("shop::REQ-00004-1", "The cart shall total", "draft", "shop::Cart"));
  timeline.append("r1", revised("shop::REQ-00004-1", "The cart shall total", "draft", "shop::Basket"));
  timeline.append("r2", revised("shop::REQ-00004-1", "The cart shall total", "draft", "shop::Trolley"));
  const auto lives = timeline.lives({"package", "class"});
  ASSERT_EQ(lives.boxes(), 2u);
  EXPECT_EQ(lives.key(1), "shop::Trolley");
  EXPECT_EQ(lives.was(1), (std::vector<std::pair<std::uint32_t, std::string_view>>{{1, "shop::Cart"}, {2, "shop::Basket"}}));
  EXPECT_TRUE(lives.was(0).empty());
  drift::core::emit::JsonSink sink(false);
  lives.write(sink);
  const std::string json = sink.result();
  EXPECT_NE(json.find(R"("parent":0,"was":[[1,"shop::Cart"],[2,"shop::Basket"]],"weight")"), std::string::npos) << json;
  EXPECT_NE(json.find(R"({"key":"shop","kind":"package","life":[[0,3]],"parent":-1,"weight")"), std::string::npos) << json;
}

/// A key's history counts a place by its file: a step where it only shifts line or column does not touch it, one where
/// it is written in another file moves it (DS-1157, REQ-01311-1).
// @verifies VER-01311-1
TEST(TestTimeline, AKeysHistoryCountsAPlaceByItsFile) {
  const auto at = [](const std::string& place) {
    FactBase facts;
    declare(facts);
    facts.entity("p", "package", "");
    facts.entity("p::A", "class", "p");
    facts.value("p::A", "title", "A");
    facts.value("p::A", "at", place);
    facts.seal();
    return facts;
  };
  Timeline timeline;
  timeline.append("r0", at("a.ds:3:1"));
  timeline.append("r1", at("a.ds:9:4"));  // shifted below an edit
  timeline.append("r2", at("b.ds:9:4"));  // written in another file
  const History a = timeline.history("p::A");
  ASSERT_EQ(a.events.size(), 2u);
  EXPECT_EQ(a.events[0].happened, Happened::Added);
  EXPECT_EQ(a.events[1].happened, Happened::Moved);
  EXPECT_EQ(a.events[1].revision, "r2");
}

}  // namespace
