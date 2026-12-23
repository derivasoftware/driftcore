#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "drift/core/kind/KindTable.hpp"

namespace {

namespace k = drift::core::kind;
using k::KindTable;

/// Two domains extend the core's bases, each loaded first in turn: every kind is found by its
/// qualified name whatever place the load order gave it, the rules' questions (is it static? does it carry a
/// lifecycle?) have the same answer, and a name declared twice, a parent the table does not hold and a name not
/// written domain:kind are refused, naming them.
// @verifies VER-01636-1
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

}  // namespace
