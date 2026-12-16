#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

#include "drift/core/facts/FactBase.hpp"
#include "drift/core/facts/Values.hpp"

namespace {

using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Perspective;

/// A method with two fields written and a class with none, sealed.
class TestValues : public ::testing::Test {
 protected:
  FactBase facts;
  std::uint32_t total = 0;
  std::uint32_t cart = 0;
  void SetUp() override {
    facts.kind("class", Perspective::Static, Containment::Keyed);
    facts.kind("method", Perspective::Static, Containment::Keyed);
    facts.field("method", "signature", FieldClass::Semantic);
    facts.field("method", "note", FieldClass::Prose);
    facts.entity("shop::Cart", "class", "");
    facts.entity("shop::Cart::total", "method", "shop::Cart");
    facts.value("shop::Cart::total", "signature", "total() -> Money");
    facts.value("shop::Cart::total", "note", "what the lines add up to");
    facts.seal();
    total = facts.entityOf("shop::Cart::total");
    cart = facts.entityOf("shop::Cart");
  }
};

/// An entity's values read in place are its fields in the order written, each with its text; one with none is empty
/// (REQ-01304-1, DS-1208).
TEST_F(TestValues, TheValuesOfAnEntityAreItsFieldsInTheOrderWritten) {
  const drift::core::facts::Values values = facts.values(total);
  ASSERT_EQ(values.size(), 2u);
  EXPECT_FALSE(values.empty());
  EXPECT_EQ(facts.fieldName(values[0].first), "signature");
  EXPECT_EQ(values[0].second, "total() -> Money");
  EXPECT_EQ(facts.fieldName(values[1].first), "note");
  EXPECT_EQ(values[1].second, "what the lines add up to");
  EXPECT_TRUE(facts.values(cart).empty());
  EXPECT_EQ(facts.values(cart).size(), 0u);
}

/// Walked from begin to end, the values are the ones indexed, in the same order (DS-1208).
TEST_F(TestValues, WalkingTheValuesGivesWhatIndexingGives) {
  const drift::core::facts::Values values = facts.values(total);
  std::vector<std::pair<std::uint32_t, std::string_view>> walked;
  for (const auto& [field, text] : values) walked.emplace_back(field, text);
  ASSERT_EQ(walked.size(), values.size());
  for (std::uint32_t i = 0; i < values.size(); ++i) EXPECT_EQ(walked[i], values[i]);
  EXPECT_TRUE(facts.values(cart).begin() == facts.values(cart).end());
}

}  // namespace
