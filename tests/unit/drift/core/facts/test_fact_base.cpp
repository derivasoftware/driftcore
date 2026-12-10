#include <gtest/gtest.h>

#include "drift/core/facts/FactBase.hpp"

namespace {

using drift::core::facts::FactBase;

/// A fact base made and sealed with nothing written holds no word, entity, relation, finding or text, and a key it
/// was never given is none, the same none its names give (REQ-01302-1).
TEST(TestFactBase, AnEmptyBaseHoldsNothingAndFindsNoKey) {
  FactBase facts;
  EXPECT_FALSE(facts.sealed());
  facts.seal();
  EXPECT_TRUE(facts.sealed());
  EXPECT_EQ(facts.kinds(), 0u);
  EXPECT_EQ(facts.relationKinds(), 0u);
  EXPECT_EQ(facts.fields(), 0u);
  EXPECT_EQ(facts.entities(), 0u);
  EXPECT_EQ(facts.relations(), 0u);
  EXPECT_EQ(facts.findings(), 0u);
  EXPECT_EQ(facts.names().size(), 0u);
  EXPECT_EQ(facts.entityOf("anything"), FactBase::none());
  EXPECT_EQ(FactBase::none(), drift::core::memory::Strings::none());
  EXPECT_EQ(facts.kindNamed("class"), FactBase::none());
  EXPECT_TRUE(facts.frame().tool.empty());
}

}  // namespace
