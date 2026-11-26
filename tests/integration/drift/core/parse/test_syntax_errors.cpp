#include <gtest/gtest.h>

#include <memory>
#include <string>

#include "driftspec/Language.hpp"
#include "drift/core/parse/Language.hpp"
#include "drift/core/parse/Parser.hpp"

namespace {

/// A syntax error says where it sits and what the place takes (REQ-00080-1), so a newcomer can
/// correct it without guessing the grammar.
class TestSyntaxErrors : public ::testing::Test {
 protected:
  static std::string detailOf(const std::string& text) {
    drift::core::parse::Parser parser{driftspec::language()};
    const auto file = parser.parseText("x.ds", text);
    EXPECT_TRUE(file.hasSyntaxErrors);
    return file.errorDetail;
  }
};

TEST_F(TestSyntaxErrors, AWordTheGrammarDoesNotTakeNamesWhatTheModuleTakes) {
  const std::string detail = detailOf("package p {\n  module m {\n    clas A { }\n  }\n}\n");
  EXPECT_NE(detail.find("unexpected `clas A {` in a module"), std::string::npos) << detail;
  EXPECT_NE(detail.find("it takes class, constraint, dataclass"), std::string::npos) << detail;
}

TEST_F(TestSyntaxErrors, ADeclarationAnInterfaceDoesNotHoldNamesWhatItHolds) {
  // a class is no part of an interface: it takes operations, annotations and fields
  const std::string detail = detailOf("package p {\n  interface i {\n    class A { }\n  }\n}\n");
  EXPECT_NE(detail.find("unexpected `class A {` in an interface"), std::string::npos) << detail;
  EXPECT_NE(detail.find("it takes operation, @annotation, key: value"), std::string::npos) << detail;
}

/// Where an error sits is said in the words of the language the text was read in (DS-523, REQ-00080-3): the core holds
/// none of them. DriftSpec's table says it in DriftSpec's words; another table, handed to the same parser, in its own;
/// and a language with no word for elsewhere says nothing there.
TEST_F(TestSyntaxErrors, WhereAnErrorSitsIsSaidInTheWordsOfTheLanguageItWasReadIn) {
  const std::string text = "package a {\n  module m {\n  }\n";
  EXPECT_EQ(detailOf(text).rfind("missing `}` in a package", 0), 0u) << detailOf(text);

  auto other = std::make_shared<drift::core::parse::Language>(*driftspec::language());
  other->places = {{"package", "dans un paquet"}};
  other->elsewhere = "";
  drift::core::parse::Parser parser{other};
  const auto inPackage = parser.parseText("x.ds", text);
  ASSERT_TRUE(inPackage.hasSyntaxErrors);
  EXPECT_EQ(inPackage.errorDetail.rfind("missing `}` dans un paquet", 0), 0u) << inPackage.errorDetail;
  const auto atTop = parser.parseText("x.ds", "bogus\n");
  ASSERT_TRUE(atTop.hasSyntaxErrors);
  EXPECT_EQ(atTop.errorDetail.find("at the top"), std::string::npos) << atTop.errorDetail;
  EXPECT_EQ(atTop.errorDetail.find("` "), std::string::npos) << atTop.errorDetail;  // no word, no space before it
}

}  // namespace
