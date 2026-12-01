#include <gtest/gtest.h>

#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/parse/Parser.hpp"
#include "sketch/Language.hpp"

namespace {

/// A workspace's files read in one call (REQ-00400-1): in one thread, each file is what parseText makes of it alone, in
/// the order given, a file that does not parse and a file in CRLF included.
TEST(TestParseAll, EachFileIsWhatParseTextMakesOfItAloneInTheOrderGiven) {
  std::vector<std::pair<std::string, std::string>> texts;
  for (int i = 0; i < 12; ++i) {
    std::string text = "group g" + std::to_string(i) + " {\n";
    for (int k = 0; k < (i % 4) * 20; ++k) text += "  box B" + std::to_string(k) + " { }\n";
    text += "}\n";
    texts.push_back({"f" + std::to_string(i) + ".sk", text});
  }
  texts.push_back({"broken.sk", "group p {\n  box A {\n    bad { }\n  }\n}\n"});
  texts.push_back({"crlf.sk", "group p {\r\n  box A { }\r\n}\r\n"});
  drift::core::parse::Parser parser{sketch::language()};
  drift::core::parse::Parser alone{sketch::language()};
  const auto all = parser.parseAll(texts);
  ASSERT_EQ(all.size(), texts.size());
  for (std::size_t i = 0; i < texts.size(); ++i) {
    const auto one = alone.parseText(texts[i].first, texts[i].second);
    EXPECT_EQ(all[i].path, texts[i].first);
    EXPECT_EQ(all[i].text, one.text) << texts[i].first;
    EXPECT_EQ(all[i].hasSyntaxErrors, one.hasSyntaxErrors) << texts[i].first;
    ASSERT_EQ(all[i].errors.size(), one.errors.size()) << texts[i].first;
    for (std::size_t e = 0; e < one.errors.size(); ++e) EXPECT_EQ(all[i].errors[e].detail, one.errors[e].detail);
    char* a = ts_node_string(ts_tree_root_node(all[i].tree.get()));
    char* b = ts_node_string(ts_tree_root_node(one.tree.get()));
    EXPECT_STREQ(a, b) << texts[i].first;
    std::free(a);
    std::free(b);
  }
  EXPECT_TRUE(parser.parseAll({}).empty());
}

}  // namespace
