#include <gtest/gtest.h>

#include <algorithm>

#include "drift/core/rules/IWords.hpp"
#include "rules/ShopTool.hpp"

namespace {

namespace t = drift::core::test;

/// A domain lends its fields, the values a closed one may hold, and the words that make a rule a warning.
TEST(TestIWords, ADomainLendsItsFieldsClosedValuesAndWarningWords) {
  const t::ShopDomain shop;
  const drift::core::rules::IWords& words = shop;
  EXPECT_NE(std::find(words.fields().begin(), words.fields().end(), "price"), words.fields().end());
  ASSERT_NE(words.values("currency"), nullptr);
  EXPECT_EQ(*words.values("currency"), (std::vector<std::string>{"EUR", "USD"}));
  EXPECT_EQ(words.values("price"), nullptr);
  EXPECT_EQ(words.severityField(), "level");
  EXPECT_EQ(words.warningValue(), "advisory");
}

}  // namespace
