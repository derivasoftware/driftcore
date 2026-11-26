#include <gtest/gtest.h>

#include <string>

#include "driftspec/Language.hpp"
#include "drift/core/parse/Parser.hpp"
#include "drift/core/parse/SyntaxError.hpp"

namespace {

using drift::core::parse::ParsedFile;
using drift::core::parse::SyntaxError;

/// The first place a tree does not parse (DS-374): placed in the file, with what is wrong there and where it sits.
class TestSyntaxError : public ::testing::Test {
 protected:
  drift::core::parse::Parser parser{driftspec::language()};

  /// `text` parsed, then described again by a SyntaxError into a copy whose error is cleared.
  struct Placed {
    bool found;
    ParsedFile file;
  };
  Placed place(const std::string& text) {
    ParsedFile file = parser.parseText("x.ds", text);
    file.errorLine = file.errorColumn = 0;
    file.errorDetail.clear();
    const bool found = SyntaxError(file.text, *driftspec::language()).place(ts_tree_root_node(file.tree.get()), file);
    return {found, file};
  }
};

TEST_F(TestSyntaxError, ATreeThatParsesHasNoErrorToPlace) {
  const Placed placed = place("package a {\n  module m {\n  }\n}\n");
  EXPECT_FALSE(placed.found);
  EXPECT_EQ(placed.file.errorLine, 0);
  EXPECT_EQ(placed.file.errorDetail, "");
}

TEST_F(TestSyntaxError, AWordTheGrammarDoesNotTakeIsQuotedWhereItIsWithWhatTheDeclarationTakes) {
  const Placed placed = place("package a {\n  module m {\n    bogus here\n  }\n}\n");
  ASSERT_TRUE(placed.found);
  EXPECT_EQ(placed.file.errorLine, 3);
  EXPECT_EQ(placed.file.errorDetail.rfind("unexpected `", 0), 0u) << placed.file.errorDetail;
  EXPECT_NE(placed.file.errorDetail.find(" in a module"), std::string::npos) << placed.file.errorDetail;
}

TEST_F(TestSyntaxError, ATokenTheParserHadToInventIsMissing) {
  const Placed placed = place("package a {\n  module m {\n  }\n");
  ASSERT_TRUE(placed.found);
  EXPECT_EQ(placed.file.errorLine, 3);
  EXPECT_EQ(placed.file.errorDetail.rfind("missing `}` in a package", 0), 0u) << placed.file.errorDetail;
}

TEST_F(TestSyntaxError, ItDescribesAFileAsTheParserDoes) {
  const std::string text = "package a {\n  module m {\n    class A {\n      + x int\n    }\n  }\n}\n";
  const ParsedFile parsed = parser.parseText("x.ds", text);
  const Placed placed = place(text);
  EXPECT_EQ(placed.file.errorLine, parsed.errorLine);
  EXPECT_EQ(placed.file.errorColumn, parsed.errorColumn);
  EXPECT_EQ(placed.file.errorDetail, parsed.errorDetail);
}

/// The words come from the language the text was read in, not from the core (DS-523): another table gives other words,
/// the nearest node it names wins, and a language with no word for elsewhere says nothing there.
TEST_F(TestSyntaxError, WhereAnErrorSitsIsSaidInTheWordsOfItsLanguage) {
  drift::core::parse::Language other = *driftspec::language();
  other.places = {{"package", "dans un paquet"}};
  other.elsewhere = "";
  const auto detail = [&](const std::string& text) {
    ParsedFile file = parser.parseText("x.ds", text);
    file.errorDetail.clear();
    EXPECT_TRUE(SyntaxError(file.text, other).place(ts_tree_root_node(file.tree.get()), file));
    return file.errorDetail;
  };
  // inside a module inside a package: the module has no words here, so the package's are the nearest
  const std::string nested = detail("package a {\n  module m {\n    bogus here\n  }\n}\n");
  EXPECT_NE(nested.find("` dans un paquet"), std::string::npos) << nested;
  EXPECT_EQ(nested.find("in a module"), std::string::npos) << nested;
  const std::string top = detail("bogus\n");
  EXPECT_EQ(top.rfind("unexpected `bogus`", 0), 0u) << top;
  EXPECT_EQ(top.find("at the top"), std::string::npos) << top;
  EXPECT_EQ(top.find("` "), std::string::npos) << top;  // no word, no space before it
}

/// DriftSpec's own table, the fixture's, says what the core said before it held no words (DS-523).
TEST_F(TestSyntaxError, DriftSpecsTableKeepsItsWords) {
  const drift::core::parse::Language& ds = *driftspec::language();
  EXPECT_EQ(ds.places.size(), 14u);
  EXPECT_EQ(ds.places.front(), std::make_pair(std::string("class_body"), std::string("in a class")));
  EXPECT_EQ(ds.elsewhere, "at the top of the file");
}

}  // namespace
