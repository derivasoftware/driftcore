#include <gtest/gtest.h>

#include <string>

#include "drift/core/workspace/QualifiedNames.hpp"

namespace {

using drift::core::workspace::QualifiedNames;

std::string root(const std::string& written) { return QualifiedNames::split(written).root; }
std::string local(const std::string& written) { return QualifiedNames::split(written).local; }

/// A root prefix is a name and one colon no other colon touches: the root, then the name inside it (REQ-00963-1).
TEST(TestQualifiedNames, ARootPrefixIsANameAndASingleColon) {
  EXPECT_EQ(root("driftspec:REQ-00001-1"), "driftspec");
  EXPECT_EQ(local("driftspec:REQ-00001-1"), "REQ-00001-1");
  EXPECT_EQ(root("driftspec:structure.class"), "driftspec");  // a kind name reads as any name
  EXPECT_EQ(local("driftspec:structure.class"), "structure.class");
  EXPECT_EQ(root("a:b:c"), "a");
  EXPECT_EQ(local("a:b:c"), "b:c");
}

/// A name's own `::` is never a root prefix: DriftSpec's ids keep theirs whole, with a root or without (REQ-00963-1).
TEST(TestQualifiedNames, ANamesOwnDoubleColonIsNeverARootPrefix) {
  EXPECT_EQ(root("p@m::C"), "");
  EXPECT_EQ(local("p@m::C"), "p@m::C");
  EXPECT_EQ(root("driftspec:p@m::C"), "driftspec");
  EXPECT_EQ(local("driftspec:p@m::C"), "p@m::C");
  EXPECT_EQ(root("a::b"), "");
  EXPECT_EQ(root("a::b:c"), "");  // what comes before the single colon holds `::`: no root's name
  EXPECT_EQ(local("a::b:c"), "a::b:c");
}

/// No root when there is nothing before or after the colon, or what is before it is no root's name (REQ-00963-1).
TEST(TestQualifiedNames, NoRootWithoutANameOnBothSides) {
  EXPECT_EQ(root(":x"), "");
  EXPECT_EQ(root("x:"), "");
  EXPECT_EQ(local("x:"), "x:");
  EXPECT_EQ(root("REQ-00001-1"), "");
  EXPECT_EQ(root("pkg@x:y"), "");
  EXPECT_EQ(root("a b:c"), "");
  EXPECT_EQ(root(""), "");
}

}  // namespace
