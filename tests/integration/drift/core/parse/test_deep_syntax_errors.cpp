// @verifies VER-00349-4
#include <gtest/gtest.h>

#include "Platform.hpp"

#include <string>

#include "drift/core/parse/Parser.hpp"
#include "sketch/Language.hpp"

namespace {

/// A syntax error deep inside nested blocks is found and described on a small stack (DS-830): the walk that looks
/// for it no longer calls itself once per level.
class TestDeepSyntaxErrors : public ::testing::Test {
 protected:
  std::string text_;
  drift::core::parse::ParsedFile parsed_;

  static void* parse(void* self) {
    auto& t = *static_cast<TestDeepSyntaxErrors*>(self);
    drift::core::parse::Parser parser{sketch::language()};
    t.parsed_ = parser.parseText("deep.sk", t.text_);
    return nullptr;
  }

  /// `levels` groups, one inside the other, with `bottom` written in the innermost, read on a thread with a stack of
  /// one megabyte, an eighth of what a program has.
  void readNested(int levels, const std::string& bottom) {
    text_.clear();
    for (int i = 0; i < levels; ++i) text_ += "group g" + std::to_string(i) + " {\n";
    text_ += bottom + "\n";
    for (int i = 0; i < levels; ++i) text_ += "}\n";
    EXPECT_TRUE(drift::core::test::SmallStack::run(std::size_t{1024} * 1024, parse, this));
  }
};

TEST_F(TestDeepSyntaxErrors, AnErrorTwentyThousandLevelsDeepIsFoundOnASmallStack) {
  readNested(20000, "bad { }");
  ASSERT_TRUE(parsed_.hasSyntaxErrors);
  EXPECT_EQ(parsed_.errorLine, 20001);  // where it is written, under the last group that opens
  EXPECT_FALSE(parsed_.errorDetail.empty());
}

TEST_F(TestDeepSyntaxErrors, AnErrorAFewLevelsDeepIsPlacedAsBefore) {
  readNested(3, "bad { }");
  ASSERT_TRUE(parsed_.hasSyntaxErrors);
  EXPECT_EQ(parsed_.errorLine, 4);
  readNested(3, "box A { }");
  EXPECT_FALSE(parsed_.hasSyntaxErrors);
}

}  // namespace
