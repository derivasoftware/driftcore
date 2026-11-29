#include <gtest/gtest.h>

#include <string>

#include "sketch/Language.hpp"
#include "drift/core/parse/Parser.hpp"
#include "drift/core/parse/SyntaxError.hpp"

namespace {

using drift::core::parse::ParsedFile;
using drift::core::parse::SyntaxError;

/// The first place a tree does not parse (DS-374): placed in the file, with what is wrong there and where it sits.
class TestSyntaxError : public ::testing::Test {
 protected:
  drift::core::parse::Parser parser{sketch::language()};

  /// `text` parsed, then described again by a SyntaxError into a copy whose error is cleared.
  struct Placed {
    bool found;
    ParsedFile file;
  };
  Placed place(const std::string& text) {
    ParsedFile file = parser.parseText("x.sk", text);
    file.errorLine = file.errorColumn = 0;
    file.errorDetail.clear();
    const bool found = SyntaxError(file.text, *sketch::language()).place(ts_tree_root_node(file.tree.get()), file);
    return {found, file};
  }
};

TEST_F(TestSyntaxError, ATreeThatParsesHasNoErrorToPlace) {
  const Placed placed = place("group a {\n  group m {\n  }\n}\n");
  EXPECT_FALSE(placed.found);
  EXPECT_EQ(placed.file.errorLine, 0);
  EXPECT_EQ(placed.file.errorDetail, "");
}

TEST_F(TestSyntaxError, AWordTheGrammarDoesNotTakeIsQuotedWhereItIsWithWhatTheDeclarationTakes) {
  const Placed placed = place("group a {\n  group m {\n    bogus here\n  }\n}\n");
  ASSERT_TRUE(placed.found);
  EXPECT_EQ(placed.file.errorLine, 3);
  EXPECT_EQ(placed.file.errorDetail.rfind("unexpected `", 0), 0u) << placed.file.errorDetail;
  EXPECT_NE(placed.file.errorDetail.find(" in a group"), std::string::npos) << placed.file.errorDetail;
}

TEST_F(TestSyntaxError, ATokenTheParserHadToInventIsMissing) {
  const Placed placed = place("group a {\n  group m {\n  }\n");
  ASSERT_TRUE(placed.found);
  EXPECT_EQ(placed.file.errorLine, 3);
  EXPECT_EQ(placed.file.errorDetail.rfind("missing `}` in a group", 0), 0u) << placed.file.errorDetail;
}

TEST_F(TestSyntaxError, ItDescribesAFileAsTheParserDoes) {
  const std::string text = "group a {\n  group m {\n    box A {\n      title x\n    }\n  }\n}\n";
  const ParsedFile parsed = parser.parseText("x.sk", text);
  const Placed placed = place(text);
  EXPECT_EQ(placed.file.errorLine, parsed.errorLine);
  EXPECT_EQ(placed.file.errorColumn, parsed.errorColumn);
  EXPECT_EQ(placed.file.errorDetail, parsed.errorDetail);
}

/// The words come from the language the text was read in, not from the core (DS-523): another table gives other words,
/// the nearest node it names wins, and a language with no word for elsewhere says nothing there.
TEST_F(TestSyntaxError, WhereAnErrorSitsIsSaidInTheWordsOfItsLanguage) {
  drift::core::parse::Language other = *sketch::language();
  other.places = {{"group", "dans un groupe"}};
  other.elsewhere = "";
  const auto detail = [&](const std::string& text) {
    ParsedFile file = parser.parseText("x.sk", text);
    file.errorDetail.clear();
    EXPECT_TRUE(SyntaxError(file.text, other).place(ts_tree_root_node(file.tree.get()), file));
    return file.errorDetail;
  };
  // inside a box inside a group: the box has no words here, so the group's are the nearest
  const std::string nested = detail("group a {\n  box m {\n    bogus here\n  }\n}\n");
  EXPECT_NE(nested.find("` dans un groupe"), std::string::npos) << nested;
  EXPECT_EQ(nested.find("in a box"), std::string::npos) << nested;
  const std::string top = detail("bogus\n");
  EXPECT_EQ(top.rfind("unexpected `bogus`", 0), 0u) << top;
  EXPECT_EQ(top.find("at the top"), std::string::npos) << top;
  EXPECT_EQ(top.find("` "), std::string::npos) << top;  // no word, no space before it
}

/// The fixture's own table is what the language hands, as it hands it (DS-523, DS-646).
TEST_F(TestSyntaxError, TheLanguagesTableKeepsItsWords) {
  const drift::core::parse::Language& sk = *sketch::language();
  EXPECT_EQ(sk.places.size(), 3u);
  EXPECT_EQ(sk.places.front(), std::make_pair(std::string("box_body"), std::string("in a box")));
  EXPECT_EQ(sk.elsewhere, "at the top of the file");
}

/// Every error no other error holds is placed, in the order of the text (DS-653): a nested error is the place of the one
/// that holds it, not a place of its own.
TEST_F(TestSyntaxError, EveryErrorNoOtherHoldsIsPlacedInOrder) {
  const ParsedFile file = parser.parseText("x.sk", "group a {\n  bx A { }\n}\ngroup b {\n  box B : { }\n}\n");
  const auto all = SyntaxError(file.text, *sketch::language()).every(ts_tree_root_node(file.tree.get()));
  ASSERT_EQ(all.size(), 2u);
  EXPECT_LT(all[0].line, all[1].line);
  EXPECT_EQ(all[0].detail.rfind("unexpected `bx A", 0), 0u) << all[0].detail;
  const ParsedFile clean = parser.parseText("y.sk", "group a { }\n");
  EXPECT_TRUE(SyntaxError(clean.text, *sketch::language()).every(ts_tree_root_node(clean.tree.get())).empty());
}

}  // namespace
