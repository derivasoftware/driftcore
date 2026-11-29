#include <vector>
#include <utility>
#include <gtest/gtest.h>

#include <memory>
#include <string>

#include "sketch/Language.hpp"
#include "drift/core/parse/Language.hpp"
#include "drift/core/parse/Parser.hpp"

namespace {

/// A syntax error says where it sits and what the place takes (REQ-00080-1), so a newcomer can
/// correct it without guessing the grammar.
class TestSyntaxErrors : public ::testing::Test {
 protected:
  static std::string detailOf(const std::string& text) {
    drift::core::parse::Parser parser{sketch::language()};
    const auto file = parser.parseText("x.sk", text);
    EXPECT_TRUE(file.hasSyntaxErrors);
    return file.errorDetail;
  }
};

TEST_F(TestSyntaxErrors, AWordTheGrammarDoesNotTakeNamesWhatTheGroupTakes) {
  const std::string detail = detailOf("group p {\n  group m {\n    bx A { }\n  }\n}\n");
  EXPECT_NE(detail.find("unexpected `bx A { }` in a group"), std::string::npos) << detail;
  EXPECT_NE(detail.find("it takes box, group, @kind value"), std::string::npos) << detail;
}

TEST_F(TestSyntaxErrors, ADeclarationABoxDoesNotHoldNamesWhatItHolds) {
  // a box is no part of a box: it takes entries and tags
  const std::string detail = detailOf("group p {\n  box b {\n    box A { }\n  }\n}\n");
  EXPECT_NE(detail.find("unexpected `box A {` in a box"), std::string::npos) << detail;
  EXPECT_NE(detail.find("it takes @kind value"), std::string::npos) << detail;
}

/// Where an error sits is said in the words of the language the text was read in (DS-523, REQ-00080-4): the core holds
/// none of them. The fixture's table says it in its words; another table, handed to the same parser, in its own;
/// and a language with no word for elsewhere says nothing there.
TEST_F(TestSyntaxErrors, WhereAnErrorSitsIsSaidInTheWordsOfTheLanguageItWasReadIn) {
  const std::string text = "group a {\n  group m {\n  }\n";
  EXPECT_EQ(detailOf(text).rfind("missing `}` in a group", 0), 0u) << detailOf(text);

  auto other = std::make_shared<drift::core::parse::Language>(*sketch::language());
  other->places = {{"group", "dans un groupe"}};
  other->elsewhere = "";
  drift::core::parse::Parser parser{other};
  const auto inPackage = parser.parseText("x.sk", text);
  ASSERT_TRUE(inPackage.hasSyntaxErrors);
  EXPECT_EQ(inPackage.errorDetail.rfind("missing `}` dans un groupe", 0), 0u) << inPackage.errorDetail;
  const auto atTop = parser.parseText("x.sk", "bogus\n");
  ASSERT_TRUE(atTop.hasSyntaxErrors);
  EXPECT_EQ(atTop.errorDetail.find("at the top"), std::string::npos) << atTop.errorDetail;
  EXPECT_EQ(atTop.errorDetail.find("` "), std::string::npos) << atTop.errorDetail;  // no word, no space before it
}

/// What a place takes, beyond its keywords, is said in the words of the language the text was read in (DS-652,
/// REQ-00080-4): sketch's word for a tag, another table's own, and none for a language that hands an empty one.
TEST_F(TestSyntaxErrors, WhatAPlaceTakesIsSaidInTheWordsOfTheLanguageItWasReadIn) {
  const std::string text = "group p {\n  group m {\n    bx A { }\n  }\n}\n";
  EXPECT_NE(detailOf(text).find("it takes box, group, @kind value"), std::string::npos) << detailOf(text);
  auto other = std::make_shared<drift::core::parse::Language>(*sketch::language());
  other->symbolWords = std::vector<std::pair<std::string, std::string>>{{"@", "@tag name"}};
  const auto tagged = drift::core::parse::Parser{other}.parseText("x.sk", text);
  EXPECT_NE(tagged.errorDetail.find("it takes box, group, @tag name"), std::string::npos) << tagged.errorDetail;
  other->symbolWords = std::vector<std::pair<std::string, std::string>>{};
  const auto bare = drift::core::parse::Parser{other}.parseText("x.sk", text);
  EXPECT_NE(bare.errorDetail.find("it takes box, group"), std::string::npos) << bare.errorDetail;
  EXPECT_EQ(bare.errorDetail.find("@"), std::string::npos) << bare.errorDetail;
}

/// Every place a file does not parse is listed, one per error no other error holds, in the order of the text, and the
/// first is the one errorLine, errorColumn and errorDetail say (DS-653, REQ-00080-4): two groups each broken on a
/// line of their own give two places, a clean file none.
TEST_F(TestSyntaxErrors, EveryPlaceAFileDoesNotParseIsListedInOrder) {
  drift::core::parse::Parser parser{sketch::language()};
  const auto file = parser.parseText("x.sk", "group a {\n  bx A { }\n}\ngroup b {\n  box B : { }\n}\n");
  ASSERT_TRUE(file.hasSyntaxErrors);
  ASSERT_EQ(file.errors.size(), 2u);
  EXPECT_EQ(file.errors[0].line, file.errorLine);
  EXPECT_EQ(file.errors[0].column, file.errorColumn);
  EXPECT_EQ(file.errors[0].detail, file.errorDetail);
  EXPECT_EQ(file.errors[0].line, 2);
  EXPECT_EQ(file.errors[1].line, 5);
  EXPECT_TRUE(parser.parseText("y.sk", "group a { }\n").errors.empty());
}

}  // namespace
