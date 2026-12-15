#include <gtest/gtest.h>

#include "drift/core/query/Naming.hpp"

namespace {

/// How a tool writes its identities (REQ-01663-1): a separator and a template mark, none until the tool says.
TEST(TestNaming, AToolSaysItsSeparatorAndTemplateMarkAndNoneIsAssumed) {
  const drift::core::query::Naming none;
  EXPECT_TRUE(none.separator.empty());
  EXPECT_EQ(none.templateMark, '\0');
  const drift::core::query::Naming ds{"::", '<'};
  EXPECT_EQ(ds.separator, "::");
  EXPECT_EQ(ds.templateMark, '<');
}

}  // namespace
