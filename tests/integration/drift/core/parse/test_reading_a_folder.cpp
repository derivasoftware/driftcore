// @verifies VER-00348-1
#include <gtest/gtest.h>

#include <filesystem>
#include <random>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "sketch/Language.hpp"
#include "drift/core/emit/SinkFactory.hpp"
#include "drift/core/parse/Parser.hpp"
#include "drift/core/text/Utf8.hpp"

namespace {

/// A folder a tool reads, written for the test: files of the language and others, one that does not parse and one
/// that is not UTF-8.
class TestReadingAFolder : public ::testing::Test {
 protected:
  void SetUp() override {
    // a folder of its own per test and per process: the evidence build runs each test alone, beside other jobs on the
    // same host, and a seed and a counter alone named the same folder in every process (DS-512)
    dir_ = std::filesystem::temp_directory_path() / ("driftcore-reading-" +
                                                     std::string(::testing::UnitTest::GetInstance()->current_test_info()->name()) +
                                                     "-" + std::to_string(std::random_device{}()));
    std::filesystem::create_directories(dir_ / "inner");
    write("b.sk", "group shop { }\n");
    write("inner/a.sk", "group shop {\n  group store { }\n}\n");
    write("c.sk", "group broken {\n  group }\n");
    write("d.sk", "group latin { title: caf\xe9 }\n");  // é in Latin-1: no UTF-8
    write("notes.txt", "not the language's\n");
  }
  void TearDown() override { std::filesystem::remove_all(dir_); }
  void write(const std::string& name, const std::string& text) { std::ofstream(dir_ / name, std::ios::binary) << text; }

  std::filesystem::path dir_;
  drift::core::parse::Parser parser{sketch::language()};
};

/// Every file of the language's extension under a folder is read into a tree, in path order, and loading never fails
/// on one file: what does not parse, or is not UTF-8, is marked where it stops (REQ-00008-2).
TEST_F(TestReadingAFolder, EveryFileOfTheLanguageIsReadInPathOrderAndABrokenOneIsMarkedWhereItStops) {
  const auto files = parser.parseDirectory(dir_.string());
  ASSERT_EQ(files.size(), 4u);  // notes.txt is no file of the language
  std::vector<std::string> names;
  for (const auto& f : files) names.push_back(std::filesystem::path(f.path).lexically_relative(dir_).generic_string());
  EXPECT_EQ(names, (std::vector<std::string>{"b.sk", "c.sk", "d.sk", "inner/a.sk"}));
  EXPECT_FALSE(files[0].hasSyntaxErrors);
  EXPECT_TRUE(files[1].hasSyntaxErrors);
  EXPECT_EQ(files[1].errorLine, 2);
  EXPECT_TRUE(files[2].hasEncodingError);
  EXPECT_FALSE(files[3].hasSyntaxErrors);
  for (const auto& f : files) EXPECT_EQ(f.language, sketch::language());  // each carries the language it was read in
}

/// A path is written with '/' on every system, and the files come in the order of those paths: a folder's files sort
/// before a file whose name goes on past the folder's name with a character above '/' (DS-913: '\\' on Windows sorted
/// them the other way round).
TEST_F(TestReadingAFolder, APathIsWrittenWithASlashOnEverySystemAndSortsSo) {
  write("inner0.sk", "group late { }\n");
  const auto files = parser.parseDirectory(dir_.string());
  ASSERT_EQ(files.size(), 5u);
  for (const auto& f : files) EXPECT_EQ(f.path.find('\\'), std::string::npos) << f.path;
  const auto endsWith = [](const std::string& path, const std::string& end) {
    return path.size() >= end.size() && path.compare(path.size() - end.size(), end.size(), end) == 0;
  };
  EXPECT_TRUE(endsWith(files[3].path, "/inner/a.sk")) << files[3].path;
  EXPECT_TRUE(endsWith(files[4].path, "/inner0.sk")) << files[4].path;
}

/// The first byte of a text that is not part of a well-formed UTF-8 character is found once, by text: the parser marks
/// the file at its line and column, and the JSON sink refuses the text (REQ-00201-1).
// @verifies VER-00343-1
TEST_F(TestReadingAFolder, ATextThatIsNotUtf8IsFoundAtItsFirstSuchByteByTheParserAndRefusedByTheJsonSink) {
  const std::string latin = "group latin { title: caf\xe9 }\n";
  EXPECT_EQ(drift::core::text::Utf8::invalidAt(latin), latin.find('\xe9'));
  const auto file = parser.parseText("d.sk", latin);
  EXPECT_TRUE(file.hasEncodingError);
  EXPECT_EQ(file.errorLine, 1);
  EXPECT_EQ(file.errorColumn, static_cast<int>(latin.find('\xe9')) + 1);
  EXPECT_TRUE(file.text.empty());  // read no further: none of it reaches a tool
  const auto json = drift::core::emit::SinkFactory::of("json", false);
  EXPECT_THROW(json->beginRecord().field("title").value("caf\xe9"), std::runtime_error);
  EXPECT_EQ(drift::core::text::Utf8::invalidAt("café"), std::string::npos);
}

}  // namespace
