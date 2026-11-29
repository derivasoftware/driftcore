#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/parse/Lookahead.hpp"
#include "drift/core/parse/Parser.hpp"
#include "sketch/Language.hpp"

namespace {

using drift::core::parse::Lookahead;
using Words = std::vector<std::pair<std::string, std::string>>;

/// What the grammar takes in one parse state (DS-374): its keywords, each once and in order, then the words the
/// language hands for the symbols the state takes (DS-652).
class TestLookahead : public ::testing::Test {
 protected:
  drift::core::parse::Parser parser{sketch::language()};
  const Words& sketchWords() const { return *sketch::language()->symbolWords; }
};

TEST_F(TestLookahead, AtTheTopOfAFileTheGrammarTakesItsDeclarations) {
  const Lookahead top(parser.language(), 1, sketchWords());
  const std::vector<std::string>& keywords = top.keywords();
  EXPECT_NE(std::find(keywords.begin(), keywords.end(), "group"), keywords.end());
  EXPECT_TRUE(std::is_sorted(keywords.begin(), keywords.end()));
  EXPECT_EQ(std::adjacent_find(keywords.begin(), keywords.end()), keywords.end());
}

TEST_F(TestLookahead, TheWordsAreTheKeywordsThenTheLanguagesWordsForItsSymbols) {
  for (const TSStateId state : {TSStateId{1}, TSStateId{2}, TSStateId{10}, TSStateId{20}}) {
    const Lookahead takes(parser.language(), state, sketchWords());
    const std::vector<std::string> words = takes.words();
    ASSERT_GE(words.size(), takes.keywords().size());
    EXPECT_TRUE(std::equal(takes.keywords().begin(), takes.keywords().end(), words.begin()));
    EXPECT_LE(words.size() - takes.keywords().size(), 1u);
    for (std::size_t i = takes.keywords().size(); i < words.size(); ++i) EXPECT_EQ(words[i], "@kind value");
  }
}

/// The words are the language's (DS-652): in a group, where a tag may start, the word handed for "@" follows the
/// keywords; a language that hands none says only the keywords; words for symbols the state does not take are not
/// said, and each word once, in the language's order.
TEST_F(TestLookahead, TheWordsForItsSymbolsAreTheLanguagesInItsOrder) {
  const std::string text = "group p {\n  \n}\n";
  const auto inGroup = [&](const Words& words) {
    auto language = std::make_shared<drift::core::parse::Language>(*sketch::language());
    language->symbolWords = words;
    return drift::core::parse::Parser(language).expectedAt(text, 1, 2);
  };
  const std::vector<std::string> sketchSays = inGroup(sketchWords());
  ASSERT_FALSE(sketchSays.empty());
  EXPECT_EQ(sketchSays.back(), "@kind value");
  const std::vector<std::string> none = inGroup({});
  EXPECT_EQ(std::find(none.begin(), none.end(), "@kind value"), none.end());
  EXPECT_EQ(none.size() + 1, sketchSays.size());
  const std::vector<std::string> other = inGroup({{"identifier", "key: text"}, {"@", "@tag"}, {"nothing", "never"}, {"@", "@tag"}});
  ASSERT_GE(other.size(), 2u);
  EXPECT_EQ(other[other.size() - 2], "key: text");
  EXPECT_EQ(other.back(), "@tag");
  EXPECT_EQ(std::count(other.begin(), other.end(), "@tag"), 1);
  EXPECT_EQ(std::find(other.begin(), other.end(), "never"), other.end());
}

/// A language that hands no table, as one that hands an empty one, is completed only in its keywords (DS-652).
TEST_F(TestLookahead, ALanguageThatHandsNoWordsIsCompletedInItsKeywordsAlone) {
  drift::core::parse::Language unset = *sketch::language();
  unset.symbolWords.reset();
  EXPECT_TRUE(Lookahead::symbolWordsOf(unset).empty());
  EXPECT_EQ(Lookahead::symbolWordsOf(*sketch::language()), sketchWords());
  auto none = std::make_shared<drift::core::parse::Language>(unset);
  const std::vector<std::string> words = drift::core::parse::Parser(none).expectedAt("group p {\n  \n}\n", 1, 2);
  EXPECT_EQ(std::find(words.begin(), words.end(), "@annotation"), words.end());
  EXPECT_EQ(std::find(words.begin(), words.end(), "key: value"), words.end());
}

TEST_F(TestLookahead, WhatTheParserCompletesWithIsWhatTheStateAfterTheLastTokenTakes) {
  // an empty file: the last thing before the place is the empty root, and the state after it is what comes next
  const drift::core::parse::ParsedFile empty = parser.parseText("x.sk", "");
  const TSStateId after = ts_node_next_parse_state(ts_tree_root_node(empty.tree.get()));
  EXPECT_EQ(parser.expectedAt("", 0, 0), Lookahead(parser.language(), after, sketchWords()).words());
}

TEST_F(TestLookahead, AStateTheGrammarDoesNotHaveTakesNothing) {
  const Lookahead none(parser.language(), static_cast<TSStateId>(ts_language_state_count(&parser.language())), sketchWords());
  EXPECT_TRUE(none.keywords().empty());
  EXPECT_TRUE(none.words().empty());
}

}  // namespace
