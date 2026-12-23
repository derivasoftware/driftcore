// @verifies VER-01496-1
#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <random>
#include <string>
#include <tuple>
#include <vector>

#include "drift/core/delta/Correspondence.hpp"
#include "drift/core/delta/Ladder.hpp"
#include "drift/core/delta/NoHints.hpp"
#include "drift/core/delta/Side.hpp"
#include "drift/core/emit/SinkFactory.hpp"
#include "drift/core/exec/ExecutorFactory.hpp"
#include "drift/core/facts/FactBase.hpp"

namespace {

using drift::core::delta::Correspondence;
using drift::core::delta::IMatchHints;
using drift::core::delta::Ladder;
using drift::core::delta::NoHints;
using drift::core::delta::Rule;
using drift::core::exec::ExecutorFactory;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Perspective;

// A small language: packages hold classes, classes hold methods; a sequence holds its messages in order.
void declare(FactBase& f) {
  f.kind("package", Perspective::Static, Containment::Keyed);
  f.kind("class", Perspective::Static, Containment::Keyed);
  f.kind("function", Perspective::Static, Containment::Keyed);
  f.kind("method", Perspective::Static, Containment::Keyed);
  f.kind("requirement", Perspective::Logic, Containment::Keyed);
  f.kind("sequence", Perspective::Dynamic, Containment::Ordered);
  f.kind("message", Perspective::Dynamic, Containment::Keyed);
  f.relationKind("uses", false);
  f.field("method", "signature", FieldClass::Semantic);
  f.field("function", "signature", FieldClass::Semantic);
  f.field("class", "doc", FieldClass::Prose);
  f.field("message", "text", FieldClass::Semantic);
  f.field("requirement", "text", FieldClass::Semantic);
}

// The name of a key is its last "::" segment: the hints of this little language.
class PathHints : public IMatchHints {
 public:
  std::string name(std::string_view key, std::string_view) const override {
    const auto at = key.rfind("::");
    return std::string(at == std::string_view::npos ? key : key.substr(at + 2));
  }
  std::string lineage(std::string_view key, std::string_view kind) const override {
    if (kind != "requirement") return {};
    return std::string(key.substr(0, key.rfind('-')));  // REQ-00004-2 -> REQ-00004
  }
  bool related(std::string_view a, std::string_view b) const override {
    return a == b || (a == "function" && b == "method") || (a == "method" && b == "function");
  }
};

void method(FactBase& f, const std::string& owner, const std::string& name, const std::string& sig) {
  f.entity(owner + "::" + name, "method", owner);
  f.value(owner + "::" + name, "signature", sig);
}

// shop: Cart(add, remove, total), Till(pay, refund, open), a sequence checkout of three messages; Till uses Cart.
void shop(FactBase& f, const std::string& cart = "shop::Cart") {
  declare(f);
  f.entity("shop", "package", "");
  f.entity(cart, "class", "shop");
  method(f, cart, "add", "(item: Item) -> void");
  method(f, cart, "remove", "(item: Item) -> void");
  method(f, cart, "total", "() -> Money");
  f.entity("shop::Till", "class", "shop");
  method(f, "shop::Till", "pay", "(cart: Cart) -> Receipt");
  method(f, "shop::Till", "refund", "(receipt: Receipt) -> Money");
  method(f, "shop::Till", "open", "() -> void");
  f.relation("uses", "shop::Till", cart, "");
  f.entity("shop::checkout", "sequence", "shop");
  const char* steps[] = {"scan", "total", "pay"};
  for (int i = 0; i < 3; ++i) {
    const std::string key = "shop::checkout::" + std::to_string(i);
    f.entity(key, "message", "shop::checkout");
    f.value(key, "text", steps[i]);
  }
}

Correspondence match(const FactBase& a, const FactBase& b, const IMatchHints& hints, std::size_t jobs = 1) {
  const auto executor = ExecutorFactory::of(jobs);
  return Ladder(*executor, hints).match(a, b);
}

const drift::core::delta::Pair* pairOf(const Correspondence& c, std::string_view before) {
  for (const auto& p : c.pairs()) {
    if (p.before == before) return &p;
  }
  return nullptr;
}

/// Every pair says what found it, the keys left unpaired are listed on each side, and each side answers the
/// other's key (REQ-01470-1).
// @verifies VER-01470-1
TEST(TestLadder, ACorrespondenceSaysWhatFoundEachPairAndListsTheUnpaired) {
  FactBase a;
  shop(a);
  a.entity("shop::Coupon", "class", "shop");
  a.seal();
  FactBase b;
  shop(b);
  b.entity("shop::Voucher", "class", "shop");
  b.seal();
  const PathHints hints;
  const Correspondence c = match(a, b, hints);
  const auto* till = pairOf(c, "shop::Till");
  ASSERT_NE(till, nullptr);
  EXPECT_EQ(till->after, "shop::Till");
  EXPECT_EQ(till->level, 1);
  EXPECT_EQ(till->rule, Rule::Key);
  EXPECT_EQ(till->ruleName(), "key");
  EXPECT_FALSE(till->proposed);
  EXPECT_EQ(c.unpairedBefore(), std::vector<std::string>{"shop::Coupon"});
  EXPECT_EQ(c.unpairedAfter(), std::vector<std::string>{"shop::Voucher"});
  EXPECT_EQ(c.afterOf("shop::Cart::add"), std::optional<std::string_view>("shop::Cart::add"));
  EXPECT_EQ(c.beforeOf("shop::Voucher"), std::nullopt);
  EXPECT_TRUE(std::is_sorted(c.pairs().begin(), c.pairs().end(),
                             [](const auto& x, const auto& y) { return x.before < y.before; }));
  // the same, written: every tool prints this document
  const auto sink = drift::core::emit::SinkFactory::json(false);
  c.emit(*sink);
  const std::string json = sink->result();
  EXPECT_NE(json.find(R"({"after":"shop::Till","before":"shop::Till","evidence":"same key","level":1,"proposed":false,"rule":"key"})"),
            std::string::npos);
  EXPECT_NE(json.find(R"("unpaired":{"after":["shop::Voucher"],"before":["shop::Coupon"]})"), std::string::npos) << json;
}

/// Equal keys pair at the first level; a message inserted in a sequence shifts the positional keys after it, and the
/// steps are aligned by position and content instead of paired by key (REQ-01471-1).
// @verifies VER-01471-1
TEST(TestLadder, EqualKeysPairAndStepsRealignAfterAnInsert) {
  FactBase a;
  shop(a);
  a.seal();
  FactBase b;
  declare(b);
  b.entity("shop", "package", "");
  b.entity("shop::checkout", "sequence", "shop");
  const char* steps[] = {"scan", "weigh", "total", "pay"};
  for (int i = 0; i < 4; ++i) {
    const std::string key = "shop::checkout::" + std::to_string(i);
    b.entity(key, "message", "shop::checkout");
    b.value(key, "text", steps[i]);
  }
  b.seal();
  const PathHints hints;
  const Correspondence c = match(a, b, hints);
  EXPECT_EQ(pairOf(c, "shop::checkout")->rule, Rule::Key);
  EXPECT_EQ(c.afterOf("shop::checkout::0"), std::optional<std::string_view>("shop::checkout::0"));
  EXPECT_EQ(c.afterOf("shop::checkout::1"), std::optional<std::string_view>("shop::checkout::2"));
  EXPECT_EQ(c.afterOf("shop::checkout::2"), std::optional<std::string_view>("shop::checkout::3"));
  EXPECT_EQ(pairOf(c, "shop::checkout::1")->rule, Rule::Aligned);
  EXPECT_EQ(c.unpairedAfter(), std::vector<std::string>{"shop::checkout::1"});
}

/// A class renamed with its members unchanged pairs by its content; the evidence names the weight, and content of
/// weight 2 or 3 is only proposed (REQ-01472-1).
// @verifies VER-01472-1
TEST(TestLadder, ARenamedClassPairsByItsContentAndThinContentIsProposed) {
  FactBase a;
  shop(a);
  a.entity("shop::Note", "class", "shop");
  method(a, "shop::Note", "text", "() -> str");
  a.seal();
  FactBase b;
  shop(b, "shop::Basket");
  b.entity("shop::Memo", "class", "shop");
  method(b, "shop::Memo", "text", "() -> str");
  b.seal();
  const PathHints hints;
  const Correspondence c = match(a, b, hints);
  const auto* cart = pairOf(c, "shop::Cart");
  ASSERT_NE(cart, nullptr);
  EXPECT_EQ(cart->after, "shop::Basket");
  EXPECT_EQ(cart->rule, Rule::Content);
  EXPECT_NE(cart->evidence.find("weight 6"), std::string::npos) << cart->evidence;
  EXPECT_FALSE(cart->proposed);
  EXPECT_EQ(pairOf(c, "shop::Cart::add")->rule, Rule::Carried);
  const auto* note = pairOf(c, "shop::Note");
  ASSERT_NE(note, nullptr);
  EXPECT_EQ(note->after, "shop::Memo");
  EXPECT_TRUE(note->proposed);
  EXPECT_EQ(c.proposed(), 1u);
}

/// The same content twice on one side is no evidence: neither copy pairs by it (REQ-01472-1).
// @verifies VER-01472-1
TEST(TestLadder, ContentThatIsNotUniqueIsNoEvidence) {
  FactBase a;
  declare(a);
  a.entity("p", "package", "");
  a.entity("p::A", "class", "p");
  method(a, "p::A", "run", "() -> void");
  method(a, "p::A", "stop", "() -> void");
  a.seal();
  FactBase b;
  declare(b);
  b.entity("p", "package", "");
  for (const char* k : {"p::B", "p::C"}) {
    b.entity(k, "class", "p");
    method(b, k, "run", "() -> void");
    method(b, k, "stop", "() -> void");
  }
  b.seal();
  const PathHints hints;
  const Correspondence c = match(a, b, hints);
  EXPECT_EQ(c.afterOf("p::A"), std::nullopt);
}

/// A class renamed and changed pairs by its anchored neighbours: the class that uses it and its package; its
/// same-named members follow it (REQ-01473-1).
// @verifies VER-01473-1
TEST(TestLadder, ARenamedAndChangedClassPairsByItsAnchoredNeighbours) {
  FactBase a;
  shop(a);
  a.seal();
  FactBase b;
  shop(b, "shop::Basket");
  method(b, "shop::Basket", "clear", "() -> void");
  b.seal();
  const PathHints hints;
  const Correspondence c = match(a, b, hints);
  const auto* cart = pairOf(c, "shop::Cart");
  ASSERT_NE(cart, nullptr);
  EXPECT_EQ(cart->after, "shop::Basket");
  EXPECT_EQ(cart->rule, Rule::Neighbours);
  EXPECT_EQ(cart->level, 2);
  EXPECT_FALSE(cart->proposed);
  EXPECT_EQ(c.afterOf("shop::Cart::total"), std::optional<std::string_view>("shop::Basket::total"));
  EXPECT_EQ(c.unpairedAfter(), std::vector<std::string>{"shop::Basket::clear"});
}

// A sequence of frames, each a step holding one keyed message "m" of the given text; one more frame in front when
// asked, so every frame's key shifts by one.
// A frame keeps its messages keyed (ds today) or in order (dd, and ds with DS-1058): the ladder pairs both.
void frames(FactBase& f, bool inserted, Containment frameChildren) {
  declare(f);
  f.kind("frame", Perspective::Dynamic, frameChildren);
  f.entity("p", "package", "");
  f.entity("p::s", "sequence", "p");
  std::vector<std::string> texts = {"open", "read"};
  if (inserted) texts.insert(texts.begin(), "check");
  for (std::size_t i = 0; i < texts.size(); ++i) {
    const std::string frame = "p::s::" + std::to_string(i);
    f.entity(frame, "frame", "p::s");
    f.entity(frame + "::m", "message", frame);
    f.value(frame + "::m", "text", texts[i]);
  }
  f.seal();
}

/// A frame is known by what it holds: realigned after an insert, it brings its message, carried when the frame keeps
/// its messages keyed and aligned when it keeps them in order, taken outright either way (REQ-01471-1, REQ-01473-1).
// @verifies VER-01473-1
TEST(TestLadder, AnAlignedStepCarriesItsKeyedChildren) {
  const PathHints hints;
  for (const auto [shape, rule] : {std::pair{Containment::Keyed, Rule::Carried},
                                   std::pair{Containment::Ordered, Rule::Aligned}}) {
    FactBase a;
    frames(a, false, shape);
    FactBase b;
    frames(b, true, shape);
    const Correspondence c = match(a, b, hints);
    EXPECT_EQ(c.afterOf("p::s::0"), std::optional<std::string_view>("p::s::1"));
    EXPECT_EQ(pairOf(c, "p::s::0")->rule, Rule::Aligned);
    const auto* message = pairOf(c, "p::s::0::m");
    ASSERT_NE(message, nullptr);
    EXPECT_EQ(message->after, "p::s::1::m");
    EXPECT_EQ(message->rule, rule);
    EXPECT_FALSE(message->proposed);
    EXPECT_EQ(c.afterOf("p::s::1::m"), std::optional<std::string_view>("p::s::2::m"));
    EXPECT_EQ(c.unpairedAfter(), (std::vector<std::string>{"p::s::0", "p::s::0::m"}));
  }
}

/// One anchor and the same name is enough, but only proposed; two candidates with the same evidence are a tie, and
/// nothing pairs (REQ-01473-1).
// @verifies VER-01473-1
TEST(TestLadder, OneAnchorAndTheSameNameIsProposedAndATieIsNothing) {
  FactBase a;
  declare(a);
  a.entity("p", "package", "");
  a.entity("q", "package", "");
  a.entity("p::Log", "class", "p");
  a.seal();
  FactBase b;
  declare(b);
  b.entity("p", "package", "");
  b.entity("q", "package", "");
  b.entity("q::Log", "class", "q");
  b.seal();
  const PathHints hints;
  // p::Log moved to q: no content, its only anchor is... none in common; the same name under another parent.
  Correspondence c = match(a, b, hints);
  EXPECT_EQ(c.afterOf("p::Log"), std::nullopt);

  FactBase a2;
  declare(a2);
  a2.entity("p", "package", "");
  a2.entity("p::Log", "class", "p");
  a2.entity("p::Old", "class", "p");
  a2.relation("uses", "p::Log", "p::Old", "");
  a2.seal();
  FactBase b2;
  declare(b2);
  b2.entity("p", "package", "");
  b2.entity("p::Journal", "class", "p");
  b2.entity("p::Log", "class", "p");
  b2.relation("uses", "p::Journal", "p::Old", "");
  b2.entity("p::Old", "class", "p");
  b2.seal();
  c = match(a2, b2, hints);
  EXPECT_EQ(c.afterOf("p::Log"), std::optional<std::string_view>("p::Log"));  // identity first
  FactBase a3;
  declare(a3);
  a3.entity("p", "package", "");
  a3.entity("p::Ledger", "class", "p");
  a3.seal();
  FactBase b3;
  declare(b3);
  b3.entity("p", "package", "");
  b3.entity("p::Book", "class", "p");
  b3.entity("p::Diary", "class", "p");
  b3.seal();
  c = match(a3, b3, hints);
  EXPECT_EQ(c.afterOf("p::Ledger"), std::nullopt);  // one anchor (p) each, no name: a tie, and not enough
}

/// The tool's lineage pairs a revised requirement, and a function become a method pairs as one element because the
/// tool says the kinds are related; with no hints neither happens (REQ-01474-1).
// @verifies VER-01474-1
TEST(TestLadder, LineageAndRelatedKindsComeFromTheToolsHints) {
  FactBase a;
  declare(a);
  a.entity("p", "package", "");
  a.entity("REQ-00004-1", "requirement", "");
  a.value("REQ-00004-1", "text", "The shop shall sell.");
  a.entity("p::Cart", "class", "p");
  a.entity("p::Cart::total", "function", "p::Cart");
  a.value("p::Cart::total", "signature", "() -> Money");
  a.seal();
  FactBase b;
  declare(b);
  b.entity("p", "package", "");
  b.entity("REQ-00004-2", "requirement", "");
  b.value("REQ-00004-2", "text", "The shop shall sell and refund.");
  b.entity("p::Cart", "class", "p");
  b.entity("p::Cart::total", "method", "p::Cart");
  b.value("p::Cart::total", "signature", "() -> Money");
  b.seal();
  const PathHints hints;
  Correspondence c = match(a, b, hints);
  const auto* req = pairOf(c, "REQ-00004-1");
  ASSERT_NE(req, nullptr);
  EXPECT_EQ(req->after, "REQ-00004-2");
  EXPECT_EQ(req->rule, Rule::Lineage);
  EXPECT_EQ(req->level, 3);
  EXPECT_EQ(c.afterOf("p::Cart::total"), std::optional<std::string_view>("p::Cart::total"));
  const NoHints none;
  c = match(a, b, none);
  EXPECT_EQ(c.afterOf("REQ-00004-1"), std::nullopt);
}

// Hints that name a key as each version does, and note each ask with its side: the step at a place is "scan" in the
// version before and "weigh" in the one after, as a step put in front moves the one there (DS-1089).
class SideHints : public PathHints {
 public:
  mutable std::vector<std::tuple<drift::core::delta::Side, std::string, std::string>> asked;
  std::string name(drift::core::delta::Side side, std::string_view key, std::string_view kind) const override {
    const std::string named = key == "shop::checkout::0" ? (side == drift::core::delta::Side::Before ? "scan" : "weigh")
                                                         : PathHints::name(key, kind);
    asked.emplace_back(side, std::string(key), named);
    return named;
  }
  using PathHints::name;
};

/// The ladder asks the tool a key's name of the version the key is in: a key both versions hold is named as each names
/// it, the version before never reading the after's name (DS-1089).
// @verifies VER-01474-1
TEST(TestLadder, TheToolIsAskedAKeysNameOfTheVersionItIsIn) {
  FactBase a;
  shop(a);
  a.seal();
  FactBase b;
  shop(b);
  b.seal();
  const SideHints hints;
  match(a, b, hints);
  std::vector<std::tuple<drift::core::delta::Side, std::string, std::string>> zero;
  for (const auto& ask : hints.asked)
    if (std::get<1>(ask) == "shop::checkout::0") zero.push_back(ask);
  ASSERT_EQ(zero.size(), 2u);  // once for each version
  std::sort(zero.begin(), zero.end());
  EXPECT_EQ(zero[0], std::make_tuple(drift::core::delta::Side::Before, std::string("shop::checkout::0"), std::string("scan")));
  EXPECT_EQ(zero[1], std::make_tuple(drift::core::delta::Side::After, std::string("shop::checkout::0"), std::string("weigh")));
  std::size_t before = 0, after = 0;
  for (const auto& ask : hints.asked) (std::get<0>(ask) == drift::core::delta::Side::Before ? before : after) += 1;
  EXPECT_EQ(before, a.entities());  // each key of each version asked once, of its own version
  EXPECT_EQ(after, b.entities());
}

// A larger model, written in the order the shuffle gives: packages, classes with members, relations between them.
void generated(FactBase& f, unsigned seed, int renamed) {
  struct Fact {
    int stage;
    std::function<void(FactBase&)> write;
  };
  std::vector<Fact> facts;
  for (int p = 0; p < 6; ++p) {
    const std::string pk = "m" + std::to_string(p);
    facts.push_back({0, [pk](FactBase& g) { g.entity(pk, "package", ""); }});
    for (int k = 0; k < 12; ++k) {
      const bool rename = (p * 12 + k) % 7 == renamed;
      const std::string ck = pk + "::" + (rename ? "R" : "C") + std::to_string(k);
      facts.push_back({1, [ck, pk](FactBase& g) { g.entity(ck, "class", pk); }});
      for (int m = 0; m < 1 + k % 4; ++m) {
        const std::string mk = ck + "::f" + std::to_string(m);
        const std::string sig = "(x: T" + std::to_string((k + m) % 5) + ") -> void";
        facts.push_back({2, [mk, ck, sig](FactBase& g) {
                           g.entity(mk, "method", ck);
                           g.value(mk, "signature", sig);
                         }});
      }
      const std::string other = pk + "::" + ((p * 12 + (k + 1) % 12) % 7 == renamed ? "R" : "C") +
                                std::to_string((k + 1) % 12);
      facts.push_back({3, [ck, other](FactBase& g) { g.relation("uses", ck, other, ""); }});
    }
    // A sequence of steps per package: its steps' written order is data, so they are one fact, written in order;
    // the renamed version inserts a step at the front, so its steps realign.
    const std::string sk = pk + "::flow";
    const bool insert = renamed >= 0;
    facts.push_back({1, [sk, pk, insert](FactBase& g) {
                       g.entity(sk, "sequence", pk);
                       std::vector<std::string> steps = {"open", "read", "close"};
                       if (insert) steps.insert(steps.begin(), "check");
                       for (std::size_t i = 0; i < steps.size(); ++i) {
                         const std::string key = sk + "::" + std::to_string(i);
                         g.entity(key, "message", sk);
                         g.value(key, "text", steps[i]);
                       }
                     }});
  }
  std::mt19937 rng(seed);
  std::shuffle(facts.begin(), facts.end(), rng);
  std::stable_sort(facts.begin(), facts.end(), [](const Fact& x, const Fact& y) { return x.stage < y.stage; });
  declare(f);
  for (const auto& fact : facts) fact.write(f);
  f.seal();
}

std::vector<std::tuple<std::string, std::string, int, std::string, bool>> rows(const Correspondence& c) {
  std::vector<std::tuple<std::string, std::string, int, std::string, bool>> out;
  for (const auto& p : c.pairs()) out.emplace_back(p.before, p.after, p.level, p.evidence, p.proposed);
  return out;
}

/// The correspondence is the same whatever order the tool wrote the facts in, and at any number of jobs
/// (REQ-01475-1).
// @verifies VER-01475-1
TEST(TestLadder, TheSameCorrespondenceInAnyOrderAndAtAnyJobCount) {
  const PathHints hints;
  FactBase a;
  generated(a, 1, -1);
  FactBase b;
  generated(b, 2, 3);
  const Correspondence reference = match(a, b, hints, 1);
  EXPECT_EQ(reference.pairs().size(), 282u);  // every entity: 6 packages, 72 classes, 180 methods, 6 flows of 3
  EXPECT_GT(std::count_if(reference.pairs().begin(), reference.pairs().end(),
                          [](const auto& p) { return p.rule != Rule::Key; }),
            0);
  for (unsigned seed : {3u, 4u, 5u}) {
    FactBase a2;
    generated(a2, seed, -1);
    FactBase b2;
    generated(b2, seed * 7, 3);
    for (std::size_t jobs : {1u, 4u, 8u}) {
      const Correspondence c = match(a2, b2, hints, jobs);
      EXPECT_EQ(rows(c), rows(reference)) << "seed " << seed << ", jobs " << jobs;
      EXPECT_EQ(c.unpairedBefore(), reference.unpairedBefore());
      EXPECT_EQ(c.unpairedAfter(), reference.unpairedAfter());
    }
  }
}

// The language lift, written in an order the seed shuffles: p holds Root, Base, A and B, each class holding run;
// before, A and B each hold lang; after, Base holds it (and Root too when `tie`), A and B none. `signature` is lang's
// after (A and B write "(x: T) -> L").
void lift(FactBase& f, bool after, const std::string& signature = "(x: T) -> L", bool tie = false, bool onlyA = false,
          unsigned seed = 0) {
  std::vector<std::function<void(FactBase&)>> facts;
  for (const char* c : {"p::Root", "p::Base", "p::A", "p::B"}) {
    const std::string k = c;
    facts.push_back([k](FactBase& g) {
      g.entity(k, "class", "p");
      g.entity(k + "::run", "method", k);
      g.value(k + "::run", "signature", "() -> void");
    });
  }
  auto lang = [](const std::string& owner, const std::string& sig) {
    return [owner, sig](FactBase& g) {
      g.entity(owner + "::lang", "method", owner);
      g.value(owner + "::lang", "signature", sig);
    };
  };
  if (!after) {
    facts.push_back(lang("p::A", "(x: T) -> L"));
    if (!onlyA) facts.push_back(lang("p::B", "(x: T) -> L"));
  } else {
    facts.push_back(lang("p::Base", signature));
    if (tie) facts.push_back(lang("p::Root", signature));
  }
  if (seed != 0) {
    std::mt19937 rng(seed);
    std::shuffle(facts.begin(), facts.end(), rng);
  }
  declare(f);
  f.entity("p", "package", "");
  for (const auto& write : facts) write(f);
  f.seal();
}

// PathHints, and A and B derive from Base, which derives from Root.
class Derived : public PathHints {
 public:
  bool inheritsFrom(std::string_view child, std::string_view ancestor) const override {
    const bool sub = child == "p::A" || child == "p::B";
    return (sub && (ancestor == "p::Base" || ancestor == "p::Root")) || (child == "p::Base" && ancestor == "p::Root");
  }
};

/// A and B's lang, moved up to Base which both derive from, is one merge: two keys before, one after, by the lifted
/// rule, taken because their content is Base::lang's; none of the three is unpaired, and no pair holds them
/// (REQ-01496-1).
TEST(TestLadder, MembersMovedUpToTheirOwnersCommonAncestorAreOneMerge) {
  FactBase a;
  lift(a, false);
  FactBase b;
  lift(b, true);
  const Correspondence c = match(a, b, Derived());
  ASSERT_EQ(c.merges().size(), 1u);
  const auto& m = c.merges()[0];
  EXPECT_EQ(m.before, (std::vector<std::string>{"p::A::lang", "p::B::lang"}));
  EXPECT_EQ(m.after, std::vector<std::string>{"p::Base::lang"});
  EXPECT_EQ(m.ruleName(), "lifted");
  EXPECT_FALSE(m.proposed);
  EXPECT_EQ(m.evidence, "same name lang moved up from p::A, p::B to p::Base");
  EXPECT_TRUE(c.unpairedBefore().empty());
  EXPECT_TRUE(c.unpairedAfter().empty());
  EXPECT_EQ(c.afterOf("p::A::lang"), std::nullopt);
  EXPECT_EQ(c.beforeOf("p::Base::lang"), std::nullopt);
}

/// One member moved up is a pair, by the lifted rule at level 3, not a merge (REQ-01496-1).
TEST(TestLadder, OneMemberMovedUpIsAPairByTheLiftedRule) {
  FactBase a;
  lift(a, false, "(x: T) -> L", false, true);
  FactBase b;
  lift(b, true);
  const Correspondence c = match(a, b, Derived());
  EXPECT_TRUE(c.merges().empty());
  const auto* p = pairOf(c, "p::A::lang");
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->after, "p::Base::lang");
  EXPECT_EQ(p->rule, Rule::Lifted);
  EXPECT_EQ(p->level, 3);
  EXPECT_FALSE(p->proposed);
}

/// Two ancestors both gaining the name is a tie: nothing is lifted, the keys stay unpaired (REQ-01473-1,
/// REQ-01496-1).
TEST(TestLadder, TwoAncestorsGainingTheNameAreATieAndNothingIsLifted) {
  FactBase a;
  lift(a, false);
  FactBase b;
  lift(b, true, "(x: T) -> L", true);
  const Correspondence c = match(a, b, Derived());
  EXPECT_TRUE(c.merges().empty());
  EXPECT_EQ(c.unpairedBefore(), (std::vector<std::string>{"p::A::lang", "p::B::lang"}));
  EXPECT_EQ(c.unpairedAfter(), (std::vector<std::string>{"p::Base::lang", "p::Root::lang"}));
}

/// A tool that does not say which key derives from which lifts nothing (REQ-01496-1).
TEST(TestLadder, NothingIsLiftedWhenTheToolSaysNoKeyDerivesFromAnother) {
  FactBase a;
  lift(a, false);
  FactBase b;
  lift(b, true);
  const Correspondence c = match(a, b, PathHints());
  EXPECT_TRUE(c.merges().empty());
  EXPECT_EQ(c.unpairedBefore(), (std::vector<std::string>{"p::A::lang", "p::B::lang"}));
  EXPECT_EQ(c.unpairedAfter(), std::vector<std::string>{"p::Base::lang"});
}

/// A member moved up whose content is not the target's rests on the name alone: the merge is proposed for a person
/// (REQ-01496-1).
TEST(TestLadder, AMergeWhoseContentDiffersIsProposed) {
  FactBase a;
  lift(a, false);
  FactBase b;
  lift(b, true, "(x: T, y: U) -> L");
  const Correspondence c = match(a, b, Derived());
  ASSERT_EQ(c.merges().size(), 1u);
  EXPECT_TRUE(c.merges()[0].proposed);
}

/// The merges are the same whatever order the facts were written in and at any number of jobs (REQ-01475-1).
TEST(TestLadder, TheSameMergesInAnyOrderAndAtAnyJobCount) {
  FactBase a;
  lift(a, false);
  FactBase b;
  lift(b, true);
  const Correspondence reference = match(a, b, Derived());
  for (unsigned seed : {3u, 4u, 5u}) {
    FactBase a2;
    lift(a2, false, "(x: T) -> L", false, false, seed);
    FactBase b2;
    lift(b2, true, "(x: T) -> L", false, false, seed * 7);
    for (std::size_t jobs : {1u, 4u, 8u}) {
      const Correspondence c = match(a2, b2, Derived(), jobs);
      ASSERT_EQ(c.merges().size(), reference.merges().size()) << "seed " << seed << ", jobs " << jobs;
      EXPECT_EQ(c.merges()[0].before, reference.merges()[0].before);
      EXPECT_EQ(c.merges()[0].after, reference.merges()[0].after);
      EXPECT_EQ(c.merges()[0].evidence, reference.merges()[0].evidence);
      EXPECT_EQ(rows(c), rows(reference));
    }
  }
}

/// A member lifted alone sets the fixpoint going again; the members of a merge stay in their merge, never paired by the
/// neighbours the lift anchored: A::lang uses C::stamp, lifted alone to Base, as Base::lang uses Base::stamp
/// (REQ-01496-1).
TEST(TestLadder, TheMembersOfAMergeStayInItWhenALiftSetsTheFixpointGoingAgain) {
  auto write = [](FactBase& f, bool after) {
    declare(f);
    f.entity("p", "package", "");
    for (const char* c : {"p::Base", "p::A", "p::B", "p::C"}) f.entity(c, "class", "p");
    auto member = [&f](const std::string& key, const std::string& owner, const std::string& sig) {
      f.entity(key, "method", owner);
      f.value(key, "signature", sig);
    };
    if (!after) {
      member("p::A::lang", "p::A", "(x: T) -> L");
      member("p::B::lang", "p::B", "(x: T) -> L");
      member("p::C::stamp", "p::C", "() -> D");
      f.relation("uses", "p::A::lang", "p::C::stamp", "");
    } else {
      member("p::Base::lang", "p::Base", "(x: T) -> L");
      member("p::Base::stamp", "p::Base", "() -> D");
      f.relation("uses", "p::Base::lang", "p::Base::stamp", "");
    }
    f.seal();
  };
  class AllDerive : public PathHints {
   public:
    bool inheritsFrom(std::string_view child, std::string_view ancestor) const override {
      return child != "p::Base" && ancestor == "p::Base";
    }
  };
  FactBase a;
  write(a, false);
  FactBase b;
  write(b, true);
  const Correspondence c = match(a, b, AllDerive());
  ASSERT_NE(pairOf(c, "p::C::stamp"), nullptr);
  EXPECT_EQ(pairOf(c, "p::C::stamp")->rule, Rule::Lifted);
  ASSERT_EQ(c.merges().size(), 1u);
  EXPECT_EQ(c.merges()[0].before, (std::vector<std::string>{"p::A::lang", "p::B::lang"}));
  EXPECT_EQ(pairOf(c, "p::A::lang"), nullptr);
  EXPECT_EQ(c.beforeOf("p::Base::lang"), std::nullopt);
}

}  // namespace
