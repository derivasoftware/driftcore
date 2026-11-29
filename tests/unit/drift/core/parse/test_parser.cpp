#include <stdexcept>
#include <random>
#include <fstream>
#include <filesystem>
#include <gtest/gtest.h>

#include <algorithm>

#include "sketch/Language.hpp"
#include "drift/core/parse/Parser.hpp"

namespace {

class TestParser : public ::testing::Test {};

TEST_F(TestParser, ParsesAWholeWorkspaceWithoutSyntaxErrors) {
  drift::core::parse::Parser parser{sketch::language()};
  const auto files = parser.parseDirectory(SKETCH_CORPUS_DIR);
  ASSERT_EQ(files.size(), 4u);
  for (const auto& f : files) EXPECT_FALSE(f.hasSyntaxErrors) << f.path;
}

TEST_F(TestParser, ReportsSyntaxErrors) {
  drift::core::parse::Parser parser{sketch::language()};
  const auto file = parser.parseText("x.sk", "group ds { box {");
  EXPECT_TRUE(file.hasSyntaxErrors);
}

TEST_F(TestParser, ReportsWhereTheFileStopsParsing) {
  drift::core::parse::Parser parser{sketch::language()};
  const auto file = parser.parseText("x.sk",
                                     "group a {\n"
                                     "  group m {\n"
                                     "    box A {\n"
                                     "      title: x\n"
                                     "      @tag b.c\n"
                                     "    }\n"
                                     "  }\n"
                                     "}\n");
  ASSERT_TRUE(file.hasSyntaxErrors);
  EXPECT_EQ(file.errorLine, 5);  // the dot a tag's value does not take, not the top of the file
  EXPECT_GT(file.errorColumn, 1);
  EXPECT_FALSE(file.errorDetail.empty());
}

TEST_F(TestParser, TheQuotedTextIsCutOnACodePointBoundary) {
  // DS-334: an arrow (three bytes) across the cut once left half a character, and the JSON of the
  // findings refused the message
  drift::core::parse::Parser parser{sketch::language()};
  const auto file = parser.parseText("x.sk", "group a { }\n&c><le only knows it  \u2192 aggregation\n");
  ASSERT_TRUE(file.hasSyntaxErrors);
  const std::string& detail = file.errorDetail;
  ASSERT_NE(detail.find("..."), std::string::npos);  // the quote was cut
  for (std::size_t i = 0; i < detail.size();) {      // every lead byte has all its continuation bytes
    const auto lead = static_cast<unsigned char>(detail[i]);
    const std::size_t length = lead < 0x80 ? 1 : (lead >> 5) == 0x6 ? 2 : (lead >> 4) == 0xE ? 3 : (lead >> 3) == 0x1E ? 4 : 0;
    ASSERT_GT(length, 0u) << "a continuation byte where a character starts, at " << i;
    for (std::size_t k = 1; k < length; ++k)
      ASSERT_EQ(static_cast<unsigned char>(detail[i + k]) & 0xC0, 0x80) << "a character cut at " << i;
    i += length;
  }
}

TEST_F(TestParser, AFileThatParsesHasNoErrorPlace) {
  drift::core::parse::Parser parser{sketch::language()};
  const auto file = parser.parseText("x.sk", "group a { }\n");
  EXPECT_FALSE(file.hasSyntaxErrors);
  EXPECT_EQ(file.errorLine, 0);
}

TEST_F(TestParser, AFileThatIsNotUtf8IsMarkedAtTheLineAndColumnOfItsFirstSuchByte) {
  // DS-411: a Latin-1 é once checked clean and failed every JSON output; it is marked where it is, and read no further
  drift::core::parse::Parser parser{sketch::language()};
  const auto file = parser.parseText("x.sk", "group p {\n  box R {\n    title: caf\xe9 latin1\n  }\n}\n");
  EXPECT_TRUE(file.hasEncodingError);
  EXPECT_FALSE(file.hasSyntaxErrors);
  EXPECT_EQ(file.errorLine, 3);
  EXPECT_EQ(file.errorColumn, 15);  // "    title: caf" is 14 bytes before it
  EXPECT_EQ(file.errorDetail, "byte 0xE9 is not part of a character");
  ASSERT_EQ(file.errors.size(), 1u);  // the one place it is listed at too (DS-653)
  EXPECT_EQ(file.errors[0].line, 3);
  EXPECT_EQ(file.errors[0].detail, file.errorDetail);
  EXPECT_TRUE(file.text.empty());  // nothing of it reaches the model
  ASSERT_TRUE(file.tree);
  EXPECT_EQ(ts_node_child_count(ts_tree_root_node(file.tree.get())), 0u);

  // the column counts bytes, as a syntax error's does: a character of two bytes before it on its line is two columns
  const auto wide = parser.parseText("w.sk", "// \xc3\xa9\xff\n");
  EXPECT_EQ(wide.errorLine, 1);
  EXPECT_EQ(wide.errorColumn, 6);
  EXPECT_EQ(wide.errorDetail, "byte 0xFF is not part of a character");
  // a file written on Windows: its carriage returns end no line and move no column
  const auto crlf = parser.parseText("c.sk", "group p {\r\n  \x80\r\n}\r\n");
  EXPECT_EQ(crlf.errorLine, 2);
  EXPECT_EQ(crlf.errorColumn, 3);
  // the first byte of the text
  const auto first = parser.parseText("f.sk", "\xc0\x80group p { }\n");
  EXPECT_EQ(first.errorLine, 1);
  EXPECT_EQ(first.errorColumn, 1);
  // a file that is UTF-8 is not marked
  EXPECT_FALSE(parser.parseText("u.sk", "group p { }  // caf\xc3\xa9\n").hasEncodingError);
}

TEST_F(TestParser, WhatTheGrammarTakesAtAPlaceFollowsTheTokenBeforeIt) {
  drift::core::parse::Parser parser{sketch::language()};
  const auto inModule = parser.expectedAt("group p {\n  group m {\n    \n  }\n}\n", 2, 4);
  EXPECT_NE(std::find(inModule.begin(), inModule.end(), "box"), inModule.end());
  EXPECT_NE(std::find(inModule.begin(), inModule.end(), "@kind value"), inModule.end());
  const auto atTop = parser.expectedAt("", 0, 0);
  EXPECT_NE(std::find(atTop.begin(), atTop.end(), "group"), atTop.end());
}

/// A file is read whole and parsed as its text is (REQ-00008-4), its path kept; a file that cannot be read throws.
TEST_F(TestParser, AFileIsReadWholeAndParsedAsItsText) {
  const std::filesystem::path path =
      std::filesystem::temp_directory_path() / ("driftcore-parse-file-" + std::to_string(std::random_device{}()) + ".sk");
  { std::ofstream(path, std::ios::binary) << "group shop {\n  box Till { }\n}\n"; }
  drift::core::parse::Parser parser{sketch::language()};
  const auto file = parser.parseFile(path.string());
  std::filesystem::remove(path);
  EXPECT_EQ(file.path, path.string());
  EXPECT_FALSE(file.hasSyntaxErrors);
  EXPECT_EQ(file.text, parser.parseText("x.sk", "group shop {\n  box Till { }\n}\n").text);
  EXPECT_THROW(parser.parseFile(path.string()), std::runtime_error);  // gone now
}

}  // namespace
