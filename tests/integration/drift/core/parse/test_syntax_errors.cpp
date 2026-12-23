// @verifies VER-00349-4
#include <vector>
#include <utility>
#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <string>

#include "Budget.hpp"
#include "outline/Language.hpp"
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

/// After an earlier error, an error sits in the box the text before it left it in, not in one the earlier error closed
/// early (DS-659): the first error's "{" was taken by the error, its "}" closed the box, and what follows is still
/// written inside it. The first error is said as before.
// @verifies VER-00349-4
// @verifies VER-00425-1
TEST_F(TestSyntaxErrors, AfterAnEarlierErrorAnErrorSitsInTheBoxTheTextLeftItIn) {
  drift::core::parse::Parser parser{sketch::language()};
  const auto inBox = parser.parseText("x.sk", "group p {\n  box A {\n    bad { }\n    worse { }\n  }\n}\n");
  ASSERT_EQ(inBox.errors.size(), 3u);
  EXPECT_EQ(inBox.errors[0].detail.rfind("unexpected `bad {` in a box", 0), 0u) << inBox.errors[0].detail;
  EXPECT_EQ(inBox.errors[1].detail.rfind("unexpected `worse { }` in a box", 0), 0u) << inBox.errors[1].detail;
  EXPECT_EQ(inBox.errors[2].detail.rfind("unexpected `}` in a group", 0), 0u) << inBox.errors[2].detail;  // the group's own
  const auto inGroup = parser.parseText("y.sk", "group p {\n  group m {\n    bx A { }\n    bx B { }\n  }\n}\n");
  ASSERT_EQ(inGroup.errors.size(), 3u);
  EXPECT_EQ(inGroup.errors[1].detail.rfind("unexpected `bx B { }` in a group", 0), 0u) << inGroup.errors[1].detail;
  // with no earlier error, where an error sits is the tree's, as before
  const auto once = parser.parseText("z.sk", "group p {\n  box A {\n    bad here\n  }\n}\n");
  ASSERT_FALSE(once.errors.empty());
  EXPECT_NE(once.errors[0].detail.find(" in a box"), std::string::npos) << once.errors[0].detail;
}

/// An error that starts on a line before the first error inside it is said where it starts (DS-978): recovery took
/// the misspelt opener `bx A {` and what follows it into one error, and the `{` it then met inside is an echo of it.
// @verifies VER-00956-1
TEST_F(TestSyntaxErrors, AnErrorThatStartsOnALineBeforeItsInnerOneIsSaidWhereItStarts) {
  drift::core::parse::Parser parser{sketch::language()};
  const auto f = parser.parseText("x.sk", "group p {\n  bx A {\n    box B {\n      : z\n    }\n  }\n}\n");
  ASSERT_FALSE(f.errors.empty());
  EXPECT_EQ(f.errors[0].line, 2);
  EXPECT_EQ(f.errors[0].column, 3);
  EXPECT_EQ(f.errors[0].detail.rfind("unexpected `bx A {`", 0), 0u) << f.errors[0].detail;
  EXPECT_EQ(f.errorLine, 2);  // the first place, as place() gives it
}

/// Recovery may take a second misspelt opener into the error of the first, as driftspec's does (outline is a slice of
/// its grammar): the declaration that starts over at the error's column, once the first block has closed, is an error
/// of its own. A line at that column still inside the first block, or after a block never closed, is not (DS-986).
// @verifies VER-00957-1
TEST_F(TestSyntaxErrors, ADeclarationThatStartsOverInsideAnErrorIsAnErrorOfItsOwn) {
  drift::core::parse::Parser parser{outline::language()};
  const auto two = parser.parseText("x.ol",
                                    "package p {\n  module m {\n    clas A {\n      + run() -> int\n    }\n"
                                    "    clas B {\n      + stop() -> int\n    }\n  }\n}\n");
  std::vector<int> lines;
  for (const auto& e : two.errors) lines.push_back(e.line);
  ASSERT_GE(two.errors.size(), 2u);
  EXPECT_EQ(std::vector<int>(lines.begin(), lines.begin() + 2), (std::vector<int>{3, 6}));
  EXPECT_EQ(two.errors[1].column, 5);
  EXPECT_EQ(two.errors[1].detail.rfind("unexpected `clas B {`", 0), 0u) << two.errors[1].detail;
  const auto open = parser.parseText("x.ol", "package p {\n  module m {\n    clas A {\n    clas B {\n    clas C {\n  }\n}\n");
  for (const auto& e : open.errors) EXPECT_NE(e.detail.rfind("unexpected `clas B", 0), 0u) << e.detail;  // never closed
  const auto inside = parser.parseText("x.ol", "package p {\n  module m {\n    clas A {\n    + run() -> int\n    }\n  }\n}\n");
  for (const auto& e : inside.errors) EXPECT_NE(e.line, 4) << e.detail;  // at the column, but inside clas A
}

/// After an earlier error the box is read from the text, and the parser's own state is another box's: a list of what
/// that state takes would contradict the box named, so none is given there (DS-854, LANG-04).
// @verifies VER-00425-1
TEST_F(TestSyntaxErrors, AfterAnEarlierErrorNoListContradictsTheBoxItNames) {
  drift::core::parse::Parser parser{sketch::language()};
  const auto f = parser.parseText("x.sk", "group p {\n  box A {\n    bad x {\n      kind v\n    } more {\n    }\n  }\n}\n");
  ASSERT_GE(f.errors.size(), 2u);
  EXPECT_EQ(f.errors[0].detail, "unexpected `bad x {` in a box; it takes @kind value");  // the first: no guess, its list
  EXPECT_EQ(f.errors[1].detail, "unexpected `more {` in a box");  // a box takes no box and no group: no list at all
}

/// Describing a file's errors costs in proportion to its size (CST-00841-1): four times the lines cost about four times
/// as much, not sixteen, whether many lines stand open after one error or each line is an error of its own. The cost is
/// counted in instructions (DDEV-1655), the same on any machine and under any load, so the bound can be tight.
/// What four times the lines may cost, counted (was nine times the best of seven timings, DS-913): counted 3.96 and
/// 4.04 times (DDEV-1655), so a description that went quadratic, sixteen times, is far over.
constexpr std::uint64_t kFourTimesTheLinesPercent = 500;

// @verifies VER-00841-1
TEST_F(TestSyntaxErrors, FourTimesTheLinesCostFarLessThanSixteenTimes) {
  drift::core::parse::Parser parser{sketch::language()};
  std::string skipped;
  const auto cost = [&parser, &skipped](const std::string& line, int lines) {
    std::string text = "group p {\n";
    for (int i = 0; i < lines; ++i) text += line;
    bool broken = false;
    const drift::core::test::BudgetCount c =
        drift::core::test::Budget::count([&] { broken = parser.parseText("x.sk", text).hasSyntaxErrors; });
    EXPECT_TRUE(broken);
    EXPECT_LT(c.seconds, drift::core::test::Budget::kHangSeconds) << lines << " lines hung: " << c.seconds << " s";
    skipped = drift::core::test::Budget::whyNot(c);
    return c.instructions;
  };
  for (const std::string line : {"group g {\n", "  bad { }\n  box B { }\n"}) {
    const auto few = cost(line, 2000);
    const auto many = cost(line, 8000);
    if (!skipped.empty()) continue;  // every case runs, under the hang guard, before the counter is missed
    RecordProperty(line, std::to_string(many) + " / " + std::to_string(few));
    EXPECT_LT(100 * many, kFourTimesTheLinesPercent * few) << line << ": " << many << " instructions against " << few;
  }
  if (!skipped.empty()) GTEST_SKIP() << skipped;
}

}  // namespace
