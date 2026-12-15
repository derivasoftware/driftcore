#include <gtest/gtest.h>

#include <algorithm>

#include "drift/core/rules/IWords.hpp"
#include "rules/ShopTool.hpp"

namespace {

namespace t = drift::core::test;

/// A domain lends its fields, which it declares (families too) and which are lists, the values a closed one may hold,
/// and the words that make a rule a warning.
TEST(TestIWords, ADomainLendsItsFieldsClosedValuesAndWarningWords) {
  const t::ShopDomain shop;
  const drift::core::rules::IWords& words = shop;
  EXPECT_NE(std::find(words.fields().begin(), words.fields().end(), "price"), words.fields().end());
  ASSERT_NE(words.values("currency"), nullptr);
  EXPECT_EQ(*words.values("currency"), (std::vector<std::string>{"EUR", "USD"}));
  EXPECT_EQ(words.values("price"), nullptr);
  EXPECT_TRUE(words.declares("price"));
  EXPECT_TRUE(words.declares("tag.colour"));  // a family of fields
  EXPECT_FALSE(words.declares("colour"));
  EXPECT_TRUE(words.isList("aisles"));
  EXPECT_FALSE(words.isList("price"));
  EXPECT_TRUE(words.identityShaped("POL-7"));  // the shape the shop gives a policy's identity
  EXPECT_FALSE(words.identityShaped("POL-"));
  EXPECT_FALSE(words.identityShaped("Cart"));
  EXPECT_EQ(words.severityField(), "level");
  EXPECT_EQ(words.warningValue(), "advisory");
}

}  // namespace

namespace {

/// A domain whose constants are written by no identity of their own: it says only what every IWords must.
class Plain : public drift::core::rules::IWords {
 public:
  const std::vector<std::string>& fields() const override { return fields_; }
  bool declares(const std::string&) const override { return false; }
  bool isList(const std::string&) const override { return false; }
  const std::vector<std::string>* values(const std::string&) const override { return nullptr; }
  const std::string& severityField() const override { return word_; }
  const std::string& warningValue() const override { return word_; }

 private:
  std::vector<std::string> fields_;
  std::string word_;
};

/// A tool that writes no constant by an identity gives no name an identity's shape, so the validator reads every
/// written name by what it resolves to alone (DS-1201 T4-1).
TEST(TestIWords, ADomainWithNoIdentitiesGivesNoNameAnIdentitysShape) {
  const Plain plain;
  const drift::core::rules::IWords& words = plain;
  EXPECT_FALSE(words.identityShaped("REQ-00001-1"));
  EXPECT_FALSE(words.identityShaped("POL-7"));
}

}  // namespace
