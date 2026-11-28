#include <gtest/gtest.h>

#include "sketch/Language.hpp"
#include "drift/core/parse/Parser.hpp"

namespace {

/// A file written on Windows: its CRLF line ends are read as LF, so a text block keeps no carriage return
/// and a node still spans what is written on its line (DS-315).
TEST(TestParsedFile, AFileWrittenOnWindowsReadsAsTheSameText) {
  drift::core::parse::Parser parser{sketch::language()};
  const auto file = parser.parseText("w.sk", "group shop {\r\n  group till {\r\n  }\r\n}\r\n");
  ASSERT_FALSE(file.hasSyntaxErrors);
  EXPECT_EQ(file.text, "group shop {\n  group till {\n  }\n}\n");
  EXPECT_EQ(file.text.find('\r'), std::string::npos);
}

}  // namespace
