#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <regex>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "drift/core/rules/Extension.hpp"
#include "drift/core/rules/FactsSurface.hpp"

namespace {

using drift::core::rules::can;
using drift::core::rules::Extension;
using Name = const std::string*;

/// Facts over a model's names, kept sorted, holding what one definition derived: the surface the search reads
/// (REQ-01660-1), with each name told by its place among the names.
class ModelFacts {
 public:
  explicit ModelFacts(std::vector<std::string> names) : names_(sorted(std::move(names))), reaches_(names_) {}

  /// The evaluator's side: what a formula's call resolves to, and a tuple the definition derives.
  void record(const std::string& owner, const std::string& written, const std::string& identity) {
    constants_[owner + "\n" + written] = identity;
  }
  bool derive(const std::vector<std::string>& tuple) {
    std::vector<Name> kept;
    for (const std::string& text : tuple) kept.push_back(placeOf(&text));
    return reaches_.insert(kept);
  }

  Name placeOf(Name name) const {
    const auto it = std::lower_bound(names_.begin(), names_.end(), *name);
    return it == names_.end() || *it != *name ? nullptr : &*it;
  }
  bool same(Name a, Name b) const { return a == b || *a == *b; }
  int kindIndex(const std::string&) const { return -1; }
  const std::vector<Name>& members(int) const { return none_; }
  const std::vector<Name>& ofKind(const std::string&) const { return none_; }
  bool isOfKind(Name, int) const { return false; }
  bool isOfKind(const std::string&, const std::string&) const { return false; }
  int relationIndex(const std::string&) const { return -1; }
  std::size_t pairs(int) const { return 0; }
  template <class Visit>
  bool eachTarget(int, Name, Visit&&) const { return true; }
  template <class Visit>
  bool eachSource(int, Name, Visit&&) const { return true; }
  template <class Visit>
  bool eachPair(int, Visit&&) const { return true; }
  Name parentOf(Name) const { return nullptr; }
  template <class Visit>
  bool eachChild(Name, Visit&&) const { return true; }
  std::uint32_t heldCount(Name) const { return 0; }
  std::string fieldOf(const std::string&, const std::string&) const { return ""; }
  std::string propertyOf(const std::string&, const std::string&) const { return ""; }
  bool flagged(const std::string&, const std::string&) const { return false; }
  std::vector<std::pair<std::string, std::string>> argsTo(const std::string&) const { return {}; }
  Name constantOf(const std::string& owner, const std::string& written) const {
    const auto it = constants_.find(owner + "\n" + written);
    return it == constants_.end() ? nullptr : &it->second;
  }
  const std::regex* patternOf(const std::string&, const std::string&) const { return nullptr; }
  const Extension* derived(const std::string& definition) const {
    return definition == "rules::reaches" && reaches_.size() ? &reaches_ : nullptr;
  }
  void reading() const { ++readers_; }
  void done() const { --readers_; }
  int readers() const { return readers_; }

 private:
  static std::vector<std::string> sorted(std::vector<std::string> names) {
    std::sort(names.begin(), names.end());
    return names;
  }
  const std::vector<std::string> names_;
  Extension reaches_;
  std::map<std::string, std::string> constants_;
  std::vector<Name> none_;
  mutable int readers_ = 0;
};

/// What the search does with a call it meets in a formula, written against the surface alone: the definition the call
/// applies, then the tuples of it holding `name` at `position`, as texts.
template <class F>
std::vector<std::string> tuplesHolding(const F& facts, const std::string& owner, const std::string& call,
                                       const std::string& name, std::size_t position) {
  std::vector<std::string> out;
  const Extension* derived = facts.derived(drift::core::rules::definitionOf(facts, owner, call));
  const Name kept = facts.placeOf(&name);
  if (!derived || !kept) return out;
  facts.reading();
  for (const std::uint32_t row : derived->with(position, kept)) {
    std::string tuple;
    for (std::size_t i = 0; i < derived->arity(); ++i) tuple += (i ? " " : "") + *derived->inserted(row)[i];
    out.push_back(tuple);
  }
  facts.done();
  return out;
}

struct CopyingFacts : ModelFacts {
  using ModelFacts::ModelFacts;
  std::vector<Name> ofKind(const std::string&) const { return {}; }
};

struct FactsWithoutDerived {
  Name constantOf(const std::string&, const std::string&) const { return nullptr; }
};

// @verifies VER-01660-1
TEST(TestFactsSurface, TheSearchReadsADefinitionsTuplesThroughAnyFactsThatGiveEveryMember) {
  EXPECT_TRUE(drift::core::rules::assertFactsSurface<ModelFacts>());
  ModelFacts facts({"shop::Cart", "shop::Order", "shop::Pay", "shop::Stock"});
  facts.record("rules::no-loop", "call:reaches", "rules::reaches");
  facts.derive({"shop::Cart", "shop::Order"});
  facts.derive({"shop::Order", "shop::Pay"});
  facts.derive({"shop::Cart", "shop::Pay"});
  facts.derive({"shop::Cart", "shop::Order"});  // once

  EXPECT_EQ(tuplesHolding(facts, "rules::no-loop", "reaches", "shop::Cart", 0),
            (std::vector<std::string>{"shop::Cart shop::Order", "shop::Cart shop::Pay"}));
  EXPECT_EQ(tuplesHolding(facts, "rules::no-loop", "reaches", "shop::Pay", 1),
            (std::vector<std::string>{"shop::Order shop::Pay", "shop::Cart shop::Pay"}));
  EXPECT_TRUE(tuplesHolding(facts, "rules::no-loop", "reaches", "shop::Stock", 0).empty());
  EXPECT_TRUE(tuplesHolding(facts, "rules::other", "reaches", "shop::Cart", 0).empty());  // no call resolved
  EXPECT_EQ(facts.readers(), 0);  // every read it started, it ended

  const auto ofKindByReference = [](const auto& f)
      -> std::enable_if_t<std::is_same<decltype(f.ofKind(std::string())), const std::vector<Name>&>::value> {};
  const auto derived = [](const auto& f) -> decltype(f.derived(std::string()), void()) {};
  EXPECT_TRUE(can<ModelFacts>(ofKindByReference));
  EXPECT_FALSE(can<CopyingFacts>(ofKindByReference));
  EXPECT_FALSE(can<FactsWithoutDerived>(derived));
}

// @verifies VER-01661-1
TEST(TestFactsSurface, ADefinitionDerivedInRoundsIsReadInNameOrderAndByNameBetweenThem) {
  const std::vector<std::string> names = {"a::A", "a::B", "a::C", "b::D"};
  Extension held{names};
  const auto at = [&](std::size_t i) { return &names[i]; };
  const auto listed = [&] {
    std::vector<std::string> out;
    for (std::size_t k = 0; k < held.size(); ++k) out.push_back(*held.row(k)[0] + ">" + *held.row(k)[1]);
    return out;
  };

  EXPECT_TRUE(held.insert({at(2), at(0)}));  // the first round
  EXPECT_TRUE(held.insert({at(0), at(1)}));
  EXPECT_EQ(listed(), (std::vector<std::string>{"a::A>a::B", "a::C>a::A"}));
  EXPECT_EQ(held.with(0, at(0)).size(), 1u);

  EXPECT_FALSE(held.insert({at(0), at(1)}));  // the next round: one already held, two new
  EXPECT_TRUE(held.insert({at(1), at(3)}));
  EXPECT_TRUE(held.insert({at(0), at(3)}));
  EXPECT_EQ(listed(), (std::vector<std::string>{"a::A>a::B", "a::A>b::D", "a::B>b::D", "a::C>a::A"}));
  EXPECT_EQ(held.with(1, at(3)), (std::vector<std::uint32_t>{2, 3}));  // by place, in the order they came
  const std::string c = "a::C";
  EXPECT_EQ(held.lowerBound(c), 3u);  // by text, wherever it is kept
}

}  // namespace
