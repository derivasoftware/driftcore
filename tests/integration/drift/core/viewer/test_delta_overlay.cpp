// @verifies VER-01483-2
#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

#include "drift/core/delta/Correspondence.hpp"
#include "drift/core/delta/History.hpp"
#include "drift/core/delta/Merge.hpp"
#include "drift/core/delta/Pair.hpp"
#include "drift/core/delta/Print.hpp"
#include "drift/core/delta/Rule.hpp"
#include "drift/core/delta/Tick.hpp"
#include "drift/core/emit/SinkFactory.hpp"
#include "drift/core/facts/FactBase.hpp"
#include "drift/core/facts/Frame.hpp"
#include "drift/core/viewer/DeltaOverlay.hpp"

namespace {

using drift::core::delta::Correspondence;
using drift::core::delta::History;
using drift::core::delta::Merge;
using drift::core::delta::Pair;
using drift::core::delta::Print;
using drift::core::delta::Rule;
using drift::core::delta::Tick;
using drift::core::emit::SinkFactory;
using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Frame;
using drift::core::facts::Perspective;
using drift::core::viewer::DeltaOverlay;
using drift::core::viewer::Mark;
using Entities = std::vector<std::vector<std::string>>;  // key, kind, parent, name, title

/// A version of a shop: each entity by its key, kind, parent, name and title, and relations of kind "uses".
FactBase version(const Entities& entities, const std::vector<std::pair<std::string, std::string>>& uses) {
  FactBase facts;
  facts.kind("package", Perspective::Static, Containment::Keyed);
  facts.kind("class", Perspective::Static, Containment::Keyed);
  facts.kind("member", Perspective::Static, Containment::Keyed);
  facts.kind("sequence", Perspective::Dynamic, Containment::Keyed);
  facts.kind("requirement", Perspective::Logic, Containment::Keyed);
  for (const char* kind : {"package", "class", "member", "sequence", "requirement"}) {
    facts.field(kind, "name", FieldClass::Semantic);
    facts.field(kind, "title", FieldClass::Prose);
  }
  facts.relationKind("uses", false);
  for (const auto& e : entities) {
    facts.entity(e[0], e[1], e[2]);
    facts.value(e[0], "name", e[3]);
    if (!e[4].empty()) facts.value(e[0], "title", e[4]);
  }
  for (const auto& [from, to] : uses) facts.relation("uses", from, to, "");
  facts.frame(Frame{"tool", "1.0", "", {"shop"}});
  facts.seal();
  return facts;
}

const Entities kBefore = {{"shop", "package", "", "shop", ""},
                          {"shop::Cart", "class", "shop", "Cart", ""},
                          {"shop::Cart::total", "member", "shop::Cart", "total", "sums the lines"},
                          {"shop::Cart::gone", "member", "shop::Cart", "gone", ""},
                          {"shop::Cart::amount", "member", "shop::Cart", "amount", ""},
                          {"shop::Line", "class", "shop", "Line", ""},
                          {"shop::Line::amount", "member", "shop::Line", "amount", ""},
                          {"shop::Pay", "class", "shop", "Pay", ""},
                          {"shop::Old", "class", "shop", "Old", ""},
                          {"REQ-1-1", "requirement", "shop", "REQ-1-1", "The cart shall total"}};
const Entities kAfter = {{"shop", "package", "", "shop", ""},
                         {"shop::Cart", "class", "shop", "Cart", ""},
                         {"shop::Cart::total", "member", "shop::Cart", "total", "sums the lines with tax"},
                         {"shop::Line", "class", "shop", "Line", ""},
                         {"shop::IPayment", "class", "shop", "IPayment", ""},
                         {"shop::Money", "class", "shop", "Money", ""},
                         {"shop::Money::amount", "member", "shop::Money", "amount", ""},
                         {"shop::Cart::total::seq", "sequence", "shop::Cart::total", "seq", ""},
                         {"REQ-1-2", "requirement", "shop", "REQ-1-2", "The cart shall total"}};

/// The ladder's answer for the shop: Pay renamed IPayment, REQ-1-1 revised as REQ-1-2, and the amount of Cart and
/// Line lifted into Money.
Correspondence ladder() {
  return Correspondence({Pair{"shop", "shop", 1}, Pair{"shop::Pay", "shop::IPayment", 2, Rule::Content, "", false},
                         Pair{"REQ-1-1", "REQ-1-2", 3, Rule::Lineage, "", false}},
                        {}, {}, {Merge{{"shop::Cart::amount", "shop::Line::amount"}, {"shop::Money::amount"}, Rule::Lifted, "", true}});
}

const Mark* markOf(const DeltaOverlay& overlay, const std::string& key) {
  for (const Mark& m : overlay.marks())
    if (m.key == key) return &m;
  return nullptr;
}

/// What a change did, laid over the later version: each entity marked added, changed (with its fields), renamed,
/// revised, merged or removed, a removed one with its kind, parent and name from the version before; the ladder's
/// pairs read as renames and merges, not as one gone and one new; relations marked; counted by mark and by
/// perspective on the tick after (DS-1081).
TEST(TestDeltaOverlay, EachEntityAChangeTouchedIsMarkedAndAPairIsOneEntity) {
  const FactBase before = version(kBefore, {});
  const FactBase after = version(kAfter, {{"shop::Line", "shop::Money"}});
  const Correspondence pairs = ladder();
  const auto delta = Print::diff(Print(before), Print(after), pairs);
  Tick from{"aaa", "", "", ""};
  Tick to{"bbb", "[DS-1] Money", "ana", "2026-12-12"};
  const DeltaOverlay overlay = DeltaOverlay::of(before, after, delta, &pairs, from, to);

  std::vector<std::pair<std::string, std::string>> marks;
  for (const Mark& m : overlay.marks()) marks.push_back({m.key, m.mark});
  EXPECT_EQ(marks, (std::vector<std::pair<std::string, std::string>>{{"REQ-1-2", "revised"},
                                                                     {"shop::Cart::gone", "removed"},
                                                                     {"shop::Cart::total", "changed"},
                                                                     {"shop::Cart::total::seq", "added"},
                                                                     {"shop::IPayment", "renamed"},
                                                                     {"shop::Money", "added"},
                                                                     {"shop::Money::amount", "merged"},
                                                                     {"shop::Old", "removed"}}));
  const Mark* renamed = markOf(overlay, "shop::IPayment");
  EXPECT_EQ(renamed->was, std::vector<std::string>{"shop::Pay"});
  EXPECT_EQ(renamed->rule, "content");
  const Mark* merged = markOf(overlay, "shop::Money::amount");
  EXPECT_EQ(merged->was, (std::vector<std::string>{"shop::Cart::amount", "shop::Line::amount"}));
  EXPECT_TRUE(merged->proposed);
  const Mark* gone = markOf(overlay, "shop::Cart::gone");
  EXPECT_EQ(gone->kind, "member");
  EXPECT_EQ(gone->parent, "shop::Cart");
  EXPECT_EQ(gone->name, "gone");
  EXPECT_EQ(markOf(overlay, "shop::Cart::total")->fields, std::vector<std::string>{"title"});
  EXPECT_EQ(markOf(overlay, "REQ-1-2")->perspective, "logic");
  ASSERT_EQ(overlay.links().size(), 1u);
  EXPECT_EQ(overlay.links()[0].mark, "added");
  using Counts = std::vector<std::pair<std::string, std::uint32_t>>;
  EXPECT_EQ(overlay.to().counts,
            (Counts{{"added", 2}, {"changed", 1}, {"merged", 1}, {"removed", 2}, {"renamed", 1}, {"revised", 1}}));
  EXPECT_EQ(overlay.to().perspectives, (Counts{{"dynamic", 1}, {"logic", 1}, {"static", 6}}));
  EXPECT_EQ(overlay.to().title, "[DS-1] Money");

  // without the ladder, every key stands alone: the renamed class is one gone and one new
  const DeltaOverlay byKey = DeltaOverlay::of(before, after, Print::diff(Print(before), Print(after)), nullptr, from, to);
  EXPECT_EQ(markOf(byKey, "shop::IPayment")->mark, "added");
  EXPECT_EQ(markOf(byKey, "shop::Pay")->mark, "removed");
}

/// The overlay is written as one document, its fields in byte order, with a marked key's history when it is given
/// one, and nothing changed is an overlay with no marks (DS-1081).
TEST(TestDeltaOverlay, ItIsWrittenAsOneDocumentWithTheHistoriesItIsGiven) {
  const FactBase before = version({{"shop", "package", "", "shop", ""}}, {});
  const FactBase after = version({{"shop", "package", "", "shop", ""}, {"shop::Cart", "class", "shop", "Cart", ""}}, {});
  DeltaOverlay overlay =
      DeltaOverlay::of(before, after, Print::diff(Print(before), Print(after)), nullptr, Tick{"aaa"}, Tick{"bbb", "Cart"});
  History history;
  history.key = "shop::Cart";
  history.events = {{1, "bbb", drift::core::delta::Happened::Added, {}, "shop::Cart"}};
  overlay.history(history);
  auto sink = SinkFactory::json(false);
  overlay.emit(*sink);
  EXPECT_EQ(sink->result(),
            "{\"after\":{\"author\":\"\",\"breaking\":false,\"counts\":{\"added\":1},\"date\":\"\",\"perspectives\":{\"static\":1},"
            "\"revision\":\"bbb\",\"title\":\"Cart\"},"
            "\"before\":{\"author\":\"\",\"breaking\":false,\"counts\":{},\"date\":\"\",\"perspectives\":{},\"revision\":\"aaa\",\"title\":\"\"},"
            "\"findings\":{\"added\":[],\"changed\":[],\"removed\":[]},"
            "\"histories\":{\"shop::Cart\":[{\"fields\":[],\"happened\":\"added\",\"key\":\"shop::Cart\",\"proposed\":false,"
            "\"revision\":\"bbb\",\"rule\":\"\",\"step\":1}]},"
            "\"links\":[],"
            "\"marks\":[{\"fields\":[],\"key\":\"shop::Cart\",\"kind\":\"class\",\"mark\":\"added\",\"name\":\"Cart\",\"parent\":\"shop\","
            "\"perspective\":\"static\",\"proposed\":false,\"rule\":\"\",\"was\":[]}]}");

  const DeltaOverlay none = DeltaOverlay::of(after, after, Print::diff(Print(after), Print(after)), nullptr, Tick{}, Tick{});
  EXPECT_TRUE(none.marks().empty());
  EXPECT_TRUE(none.to().counts.empty());
}

/// A renamed entity whose content changed too carries both on its one mark, and every key is marked once: here A is
/// renamed B with a new title and B renamed C as it was, so B is also a key the delta says changed (DS-1081, review
/// of !133).
TEST(TestDeltaOverlay, ARenameThatAlsoChangedCarriesItsFieldsOnItsOneMark) {
  const FactBase before = version({{"shop", "package", "", "shop", ""},
                                   {"shop::A", "class", "shop", "A", "holds x"},
                                   {"shop::B", "class", "shop", "B", "holds y"}},
                                  {});
  const FactBase after = version({{"shop", "package", "", "shop", ""},
                                  {"shop::B", "class", "shop", "B", "holds x and more"},
                                  {"shop::C", "class", "shop", "C", "holds y"}},
                                 {});
  const Correspondence pairs({Pair{"shop", "shop", 1}, Pair{"shop::A", "shop::B", 2, Rule::Content, "", false},
                              Pair{"shop::B", "shop::C", 3, Rule::Content, "", false}},
                             {}, {}, {});
  const auto delta = Print::diff(Print(before), Print(after), pairs);
  const DeltaOverlay overlay = DeltaOverlay::of(before, after, delta, &pairs, Tick{"aaa", "", "", ""}, Tick{"bbb", "", "", ""});

  std::vector<std::string> keys;
  for (const Mark& m : overlay.marks()) keys.push_back(m.key);
  EXPECT_EQ(keys, (std::vector<std::string>{"shop::B", "shop::C"}));
  const Mark* b = markOf(overlay, "shop::B");
  ASSERT_NE(b, nullptr);
  EXPECT_EQ(b->mark, "renamed");
  EXPECT_EQ(b->was, (std::vector<std::string>{"shop::A"}));
  EXPECT_EQ(b->fields, (std::vector<std::string>{"title"}));
  const Mark* c = markOf(overlay, "shop::C");
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->mark, "renamed");
  EXPECT_TRUE(c->fields.empty());
}

/// A pair's fields are what differs between its own two versions, never what Print says of its key, which compares
/// whatever held that key before: a clean rename into a key another entity left carries none. A key that changed and
/// moved is changed, with its parent among its fields; a pair whose kind or parent changed says so, a parent renamed
/// with it being the same parent (DS-1081, review of !136).
TEST(TestDeltaOverlay, APairsFieldsAreItsOwnAndAMoveThatAlsoChangedKeepsItsParent) {
  const FactBase before = version({{"shop", "package", "", "shop", ""},
                                   {"shop::A", "class", "shop", "A", "holds x"},
                                   {"shop::B", "class", "shop", "B", "holds y"},
                                   {"shop::Old", "class", "shop", "Old", ""},
                                   {"shop::Old::f", "member", "shop::Old", "f", ""},
                                   {"shop::P", "class", "shop", "P", ""},
                                   {"shop::P::g", "member", "shop::P", "g", "one"},
                                   {"shop::K", "class", "shop", "K", ""}},
                                  {});
  const FactBase after = version({{"shop", "package", "", "shop", ""},
                                  {"shop::B", "class", "shop", "B", "holds x"},
                                  {"shop::C", "class", "shop", "C", "holds y"},
                                  {"shop::New", "class", "shop", "New", ""},
                                  {"shop::New::f", "member", "shop::New", "f", ""},
                                  {"shop::P", "class", "shop", "P", ""},
                                  {"shop::Q", "class", "shop", "Q", ""},
                                  {"shop::P::g", "member", "shop::Q", "g", "two"},
                                  {"shop::L", "member", "shop", "L", ""}},
                                 {});
  const Correspondence pairs({Pair{"shop", "shop", 1}, Pair{"shop::A", "shop::B", 2, Rule::Content, "", false},
                              Pair{"shop::B", "shop::C", 3, Rule::Content, "", false},
                              Pair{"shop::Old", "shop::New", 4, Rule::Content, "", false},
                              Pair{"shop::Old::f", "shop::New::f", 5, Rule::Content, "", false},
                              Pair{"shop::K", "shop::L", 6, Rule::Content, "", false}},
                             {}, {}, {});
  const auto delta = Print::diff(Print(before), Print(after), pairs);
  const DeltaOverlay overlay = DeltaOverlay::of(before, after, delta, &pairs, Tick{"aaa", "", "", ""}, Tick{"bbb", "", "", ""});

  const auto fieldsOf = [&](const std::string& key) {
    const Mark* m = markOf(overlay, key);
    return m == nullptr ? std::vector<std::string>{"<none>"} : m->fields;
  };
  EXPECT_EQ(markOf(overlay, "shop::B")->mark, "renamed");
  EXPECT_TRUE(fieldsOf("shop::B").empty());  // A as it was, under the key B left
  EXPECT_TRUE(fieldsOf("shop::C").empty());
  EXPECT_TRUE(fieldsOf("shop::New::f").empty());  // its parent renamed with it
  EXPECT_EQ(fieldsOf("shop::L"), (std::vector<std::string>{"kind"}));
  EXPECT_EQ(markOf(overlay, "shop::P::g")->mark, "changed");
  EXPECT_EQ(fieldsOf("shop::P::g"), (std::vector<std::string>{"parent", "title"}));
}

/// The field a tool names its entities in is the overlay's to be told: a rename does not list it among its fields,
/// and a removed entity's ghost is named from it (DS-1081; driftspec writes '@name').
TEST(TestDeltaOverlay, TheNameFieldIsTheOneTheToolNamesItsEntitiesIn) {
  const auto named = [](const std::vector<std::vector<std::string>>& entities) {
    FactBase facts;
    facts.kind("class", Perspective::Static, Containment::Keyed);
    facts.field("class", "@name", FieldClass::Semantic);
    facts.field("class", "@flags", FieldClass::Semantic);
    for (const auto& e : entities) {
      facts.entity(e[0], "class", "");
      facts.value(e[0], "@name", e[1]);
      facts.value(e[0], "@flags", e[2]);
    }
    facts.frame(Frame{"tool", "1.0", "", {"shop"}});
    facts.seal();
    return facts;
  };
  const FactBase before = named({{"Cart", "Cart", ""}, {"Old", "Old", ""}});
  const FactBase after = named({{"Basket", "Basket", "abstract"}});
  const Correspondence pairs({Pair{"Cart", "Basket", 1, Rule::Content, "", false}}, {}, {}, {});
  const auto delta = Print::diff(Print(before), Print(after), pairs);
  const DeltaOverlay overlay = DeltaOverlay::of(before, after, delta, &pairs, Tick{"aaa"}, Tick{"bbb"}, "@name");
  const Mark* basket = markOf(overlay, "Basket");
  ASSERT_NE(basket, nullptr);
  EXPECT_EQ(basket->name, "Basket");
  EXPECT_EQ(basket->fields, (std::vector<std::string>{"@flags"}));
  const Mark* old = markOf(overlay, "Old");
  ASSERT_NE(old, nullptr);
  EXPECT_EQ(old->mark, "removed");
  EXPECT_EQ(old->name, "Old");
}

}  // namespace
