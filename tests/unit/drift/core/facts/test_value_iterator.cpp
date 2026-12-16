#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

#include "drift/core/facts/FactBase.hpp"
#include "drift/core/facts/ValueIterator.hpp"

namespace {

using drift::core::facts::Containment;
using drift::core::facts::FactBase;
using drift::core::facts::FieldClass;
using drift::core::facts::Perspective;

/// A method with two fields written and a class with none, sealed.
class TestValueIterator : public ::testing::Test {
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

/// The iterator makes each value when it is read, moves one value at a time and meets the end after the last
/// (REQ-01304-1, DS-1208).
TEST_F(TestValueIterator, ItReadsEachValueInTurnAndMeetsTheEnd) {
  const drift::core::facts::Values values = facts.values(total);
  drift::core::facts::ValueIterator at = values.begin();
  EXPECT_TRUE(at != values.end());
  EXPECT_EQ((*at).second, "total() -> Money");
  ++at;
  EXPECT_EQ(facts.fieldName((*at).first), "note");
  EXPECT_EQ((*at).second, "what the lines add up to");
  ++at;
  EXPECT_TRUE(at == values.end());
  EXPECT_FALSE(at != values.end());
}

}  // namespace
