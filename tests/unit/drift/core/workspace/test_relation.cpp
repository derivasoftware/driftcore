#include <gtest/gtest.h>

#include <vector>

#include "drift/core/finding/Location.hpp"
#include "drift/core/workspace/QualifiedNames.hpp"
#include "drift/core/workspace/Relation.hpp"

namespace {

using drift::core::finding::Location;
using drift::core::workspace::QualifiedNames;
using drift::core::workspace::Relation;

/// A relation keeps its ends and its kind as written, root prefixes included, untyped, and where it is written, so
/// the finding a tool makes of it lands on the tag (REQ-00965-1).
TEST(TestRelation, IsCarriedAsWrittenWithWhereItIsWritten) {
  std::vector<Relation> read;
  read.push_back(Relation{"driftproc:PRC-001", "satisfies", "driftspec:REQ-00001-1", Location{"bridge/b.dd", 4, 3, 4, 40}});
  const std::vector<Relation> carried = read;  // what a tool hands on, a copy away from the reader
  ASSERT_EQ(carried.size(), 1u);
  EXPECT_EQ(carried[0].from, "driftproc:PRC-001");
  EXPECT_EQ(carried[0].kind, "satisfies");
  EXPECT_EQ(QualifiedNames::split(carried[0].to).root, "driftspec");
  EXPECT_EQ(QualifiedNames::split(carried[0].to).local, "REQ-00001-1");
  EXPECT_EQ(carried[0].location.file, "bridge/b.dd");
  EXPECT_EQ(carried[0].location.line, 4);
  EXPECT_EQ(carried[0].location.column, 3);
  EXPECT_EQ(carried[0].location.endColumn, 40);
}

}  // namespace
