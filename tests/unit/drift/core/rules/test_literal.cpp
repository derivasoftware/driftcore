#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/rules/Literal.hpp"
#include "drift/core/rules/LiteralForm.hpp"
#include "drift/core/rules/Term.hpp"
#include "drift/core/rules/TermKind.hpp"

namespace {

using drift::core::rules::Literal;
using drift::core::rules::LiteralForm;
using drift::core::rules::Term;
using drift::core::rules::TermKind;

/// A literal reads as a relation unless said, not negated, over its terms, where it is written.
TEST(TestLiteral, ALiteralIsARelationUnlessSaidOverItsTermsWhereWritten) {
  Literal holds;
  EXPECT_EQ(holds.form, LiteralForm::Relation);
  EXPECT_FALSE(holds.negated);
  const Literal has{LiteralForm::Has, true, "", {Term{"x", TermKind::Variable, "types"}, Term{"v", TermKind::Variable}},
                    drift::core::finding::Location{"rules.ds", 3, 5}};
  EXPECT_EQ(has.form, LiteralForm::Has);
  EXPECT_TRUE(has.negated);
  EXPECT_EQ(has.terms.size(), 2u);
  EXPECT_EQ(has.terms[0].field, "types");
  EXPECT_EQ(has.location.line, 3);
}

}  // namespace
