#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <type_traits>

#include "drift/core/kind/Bases.hpp"
#include "drift/core/kind/CoreBases.hpp"
#include "drift/core/kind/KindTable.hpp"

namespace {

namespace k = drift::core::kind;
using k::KindTable;

/// Two domains extend the core's bases, each loaded first in turn (METADOMAIN-2 §1): every kind is found by its
/// qualified name whatever place the load order gave it, the rules' questions (is it static? does it carry a
/// lifecycle?) have the same answer, and a name declared twice, a parent the table does not hold and a name not
/// written domain:kind are refused, naming them.
TEST(TestKindTable, TwoDomainsOnTheBasesAnswerByNameAlikeInEitherOrderAndRefuseByName) {
  for (const bool designFirst : {true, false}) {
    KindTable t = KindTable::entities();
    const auto design = [&] {
      t.add("design:class", "static", {"abstract"});
      t.add("design:method", "design:class");
      t.add("design:requirement", "static", {"level"}, {"lifecycle"});
      t.add("design:system-requirement", "design:requirement");
    };
    const auto flow = [&] {
      t.add("flow:stage", "static");
      t.add("flow:activity", "dynamic", {}, {"lifecycle"});
    };
    if (designFirst) { design(); flow(); } else { flow(); design(); }
    const auto sreq = *t.idOf("design:system-requirement");
    const auto activity = *t.idOf("flow:activity");
    const auto statics = *t.idOf("static");
    EXPECT_EQ(t.nameOf(sreq), "design:system-requirement");
    EXPECT_TRUE(t.isA(sreq, statics));
    EXPECT_TRUE(t.isA(sreq, *t.idOf("design:requirement")));
    EXPECT_TRUE(t.has(sreq, "lifecycle"));
    EXPECT_TRUE(t.declares(sreq, "level"));
    EXPECT_TRUE(t.declares(sreq, "status"));
    EXPECT_TRUE(t.isA(activity, *t.idOf("dynamic")));
    EXPECT_TRUE(t.has(activity, "lifecycle"));
    EXPECT_FALSE(t.isA(activity, statics));
    EXPECT_EQ(t.descendantsOf(statics).size(), 6u);  // static, and class, method, requirement, system-requirement, stage
    const auto refused = [&](const std::string& name, const std::string& parent, const std::string& named) {
      try {
        t.add(name, parent);
        FAIL() << "accepted " << name << " under " << parent;
      } catch (const std::invalid_argument& e) {
        EXPECT_NE(std::string(e.what()).find(named), std::string::npos) << e.what();
      }
    };
    refused("design:class", "static", "design:class");
    refused("flow:gate", "flow:nothing", "flow:nothing");
    refused("gate", "logic", "domain:kind");
  }
}

/// A domain written in C++ and the kind table say the same bases: each base type is a root of its own exactly as the
/// table holds each base, and the lifecycle type carries the lifecycle trait's fields.
TEST(TestKindTable, TheBaseTypesAndTheTableSayTheSameTree) {
  const KindTable t = KindTable::entities();
  ASSERT_EQ(k::entityBases().size(), 5u) << "a base was added or removed: add or remove its type in Bases.hpp";
  for (const auto& b : k::entityBases()) EXPECT_FALSE(t.parentOf(*t.idOf(b.name)).has_value()) << b.name;
  static_assert(!std::is_base_of<k::Static, k::Dynamic>::value && !std::is_base_of<k::Static, k::Logic>::value &&
                    !std::is_base_of<k::Dynamic, k::Logic>::value && !std::is_base_of<k::Static, k::View>::value &&
                    !std::is_base_of<k::Static, k::FindingEntity>::value && !std::is_base_of<k::View, k::FindingEntity>::value,
                "the base types are roots of their own, as the table's bases are");
  k::View v;
  v.include = v.exclude = v.depth = "x";
  for (const auto& f : k::entityBases()[3].fields) EXPECT_TRUE(f == "include" || f == "exclude" || f == "depth") << f;
  k::Lifecycle l;
  l.status = l.revision = l.text = "x";
  ASSERT_EQ(k::coreTraits().size(), 1u);
  EXPECT_EQ(k::coreTraits()[0].fields, (std::vector<std::string>{"status", "revision", "text"}));
}

}  // namespace
