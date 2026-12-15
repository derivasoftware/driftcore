#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "drift/core/rules/ColumnForm.hpp"
#include "drift/core/rules/Literal.hpp"
#include "drift/core/rules/LiteralForm.hpp"
#include "drift/core/rules/TableColumn.hpp"

namespace {

using drift::core::rules::ColumnForm;
using drift::core::rules::Literal;
using drift::core::rules::LiteralForm;
using drift::core::rules::TableColumn;

/// A column reads a field unless said, of the row's variable, with the literals its where adds.
TEST(TestColumn, AColumnReadsAFieldUnlessSaidWithItsOwnLiterals) {
  TableColumn status;
  EXPECT_EQ(status.form, ColumnForm::Field);
  const TableColumn callers{"callers", ColumnForm::Related, "g", "", "name", {Literal{LiteralForm::Relation, false, "calls"}}};
  EXPECT_EQ(callers.form, ColumnForm::Related);
  EXPECT_EQ(callers.property, "name");
  EXPECT_EQ(callers.body.front().name, "calls");
}

}  // namespace
