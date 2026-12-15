#include <gtest/gtest.h>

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

/// The least facts the search can read (REQ-01660-1): every member of the surface, answering nothing but the
/// constants it is given.
struct LeastFacts {
  std::map<std::string, std::string> constants;
  std::vector<Name> none;

  Name placeOf(Name) const { return nullptr; }
  bool same(Name a, Name b) const { return a == b || *a == *b; }
  int kindIndex(const std::string&) const { return -1; }
  const std::vector<Name>& members(int) const { return none; }
  const std::vector<Name>& ofKind(const std::string&) const { return none; }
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
    const auto it = constants.find(owner + "\n" + written);
    return it == constants.end() ? nullptr : &it->second;
  }
  const std::regex* patternOf(const std::string&, const std::string&) const { return nullptr; }
  const Extension* derived(const std::string&) const { return nullptr; }
  void reading() const {}
  void done() const {}
};

/// The same, but handing its member lists out by value: a copy in the search's innermost loop.
struct CopyingFacts : LeastFacts {
  std::vector<Name> members(int) const { return none; }
};

/// Facts with no way to say what holds an entity.
struct FactsWithoutParents {
  std::uint32_t heldCount(Name) const { return 0; }
};

static_assert(drift::core::rules::assertFactsSurface<LeastFacts>(), "the least facts are facts the search reads");

const auto membersByReference = [](const auto& f)
    -> std::enable_if_t<std::is_same<decltype(f.members(0)), const std::vector<Name>&>::value> {};
const auto parentOf = [](const auto& f) -> decltype(f.parentOf(Name{}), void()) {};

TEST(TestAssertFactsSurface, FactsWithEveryMemberPassAtCompileTimeAndAtRunTime) {
  EXPECT_TRUE(drift::core::rules::assertFactsSurface<LeastFacts>());  // at run time too, where nothing is left to fail
}

TEST(TestCan, AMissingOrCopyingMemberIsToldApartWithoutACompileError) {
  EXPECT_TRUE(can<LeastFacts>(membersByReference));
  EXPECT_FALSE(can<CopyingFacts>(membersByReference));  // by value: refused, not compiled into the loop
  EXPECT_TRUE(can<LeastFacts>(parentOf));
  EXPECT_FALSE(can<FactsWithoutParents>(parentOf));  // missing: false, not a compile error
}

TEST(TestDefinitionOf, TheDefinitionAFormulaAppliesIsTheConstantTheEvaluatorRecordedForItsCall) {
  LeastFacts facts;
  facts.constants["rules::r\ncall:reaches"] = "rules::reaches";
  EXPECT_EQ(drift::core::rules::definitionOf(facts, "rules::r", "reaches"), "rules::reaches");
  EXPECT_EQ(drift::core::rules::definitionOf(facts, "rules::r", "unknown"), "");
  EXPECT_EQ(drift::core::rules::definitionOf(facts, "rules::other", "reaches"), "");
}

}  // namespace
