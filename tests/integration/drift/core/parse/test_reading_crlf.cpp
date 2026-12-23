#include <gtest/gtest.h>

#include <cstdlib>
#include <string>

#include "drift/core/parse/Parser.hpp"
#include "sketch/Language.hpp"

namespace {

/// A text written on Windows is read with LF line ends, every line and column where it was; a text with no carriage
/// return is read as it is; a lone carriage return is kept (REQ-00376-1).
// @verifies VER-00436-1
TEST(TestReadingCrlf, CrlfLineEndsAreReadAsLfAndEveryOtherByteAsItIs) {
  drift::core::parse::Parser parser{sketch::language()};
  const auto crlf = parser.parseText("w.sk", "group p {\r\n  box A { }\r\n}\r\n");
  EXPECT_EQ(crlf.text, "group p {\n  box A { }\n}\n");
  EXPECT_FALSE(crlf.hasSyntaxErrors);
  const auto lf = parser.parseText("u.sk", "group p {\n  box A { }\n}\n");
  EXPECT_EQ(lf.text, "group p {\n  box A { }\n}\n");
  char* a = ts_node_string(ts_tree_root_node(crlf.tree.get()));
  char* b = ts_node_string(ts_tree_root_node(lf.tree.get()));
  EXPECT_STREQ(a, b);  // the same tree as the LF text
  free(a);
  free(b);
  EXPECT_EQ(parser.parseText("m.sk", "a\rb\r\nc\r").text, "a\rb\nc\r");  // only a CR before an LF goes
  EXPECT_EQ(parser.parseText("d.sk", "a\r\r\nb").text, "a\r\nb");        // of two, the one before the LF
  const auto broken = parser.parseText("b.sk", "group p {\r\n  bad { }\r\n}\r\n");
  ASSERT_TRUE(broken.hasSyntaxErrors);
  EXPECT_EQ(broken.errorLine, 2);  // where the error sits, as in the LF text
  EXPECT_EQ(broken.errorColumn, parser.parseText("b2.sk", "group p {\n  bad { }\n}\n").errorColumn);
}

}  // namespace
