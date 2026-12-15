#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/rules/Term.hpp"
#include "drift/core/rules/TermKind.hpp"

namespace {

using drift::core::rules::Term;
using drift::core::rules::TermKind;

/// A term is the text written, what it is (an entity unless said), and what is read of it: a field or a property.
TEST(TestTerm, ATermIsAnEntityUnlessSaidAndReadsAFieldOrAProperty) {
  const Term entity{"shop::Cart"};
  EXPECT_EQ(entity.kind, TermKind::Entity);
  EXPECT_TRUE(entity.field.empty());
  EXPECT_TRUE(entity.property.empty());
  const Term status{"r", TermKind::Variable, "status"};
  EXPECT_EQ(status.kind, TermKind::Variable);
  EXPECT_EQ(status.field, "status");
  const Term name{"c", TermKind::Variable, "", "name"};
  EXPECT_EQ(name.property, "name");
  EXPECT_EQ((Term{"\"draft\"", TermKind::Value}).kind, TermKind::Value);
}

}  // namespace
