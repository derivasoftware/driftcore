#include <gtest/gtest.h>

#include "drift/core/delta/Pair.hpp"

namespace {

using drift::core::delta::Pair;
using drift::core::delta::Rule;

/// Each rule is named in one lower-case word, the word the evidence and a JSON face print (REQ-01470-1).
TEST(TestPair, NamesEachRuleInOneWord) {
  Pair p;
  const std::pair<Rule, const char*> rules[] = {{Rule::Key, "key"},           {Rule::Aligned, "aligned"},
                                                {Rule::Content, "content"},   {Rule::Carried, "carried"},
                                                {Rule::Neighbours, "neighbours"}, {Rule::Lineage, "lineage"},
                                                {Rule::Lifted, "lifted"}};
  for (const auto& [rule, word] : rules) {
    p.rule = rule;
    EXPECT_EQ(p.ruleName(), word);
    EXPECT_EQ(Pair::nameOf(rule), word);
  }
}

/// A pair made with nothing said is a level-1 key pair taken outright.
TEST(TestPair, DefaultsToAKeyPairTakenOutright) {
  const Pair p;
  EXPECT_EQ(p.level, 1);
  EXPECT_EQ(p.rule, Rule::Key);
  EXPECT_FALSE(p.proposed);
}

}  // namespace
