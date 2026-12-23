#include <gtest/gtest.h>

#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/exec/ExecutorFactory.hpp"
#include "drift/core/parse/Parser.hpp"
#include "sketch/Language.hpp"

namespace {

/// A workspace's files read in one call (REQ-00400-1): in one thread, each file is what parseText makes of it alone, in
/// the order given, a file that does not parse and a file in CRLF included.
// @verifies VER-00460-1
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

/// The tree, the text and the errors of each file as one string, to compare two readings byte for byte.
std::string reading(const drift::core::parse::ParsedFile& file) {
  char* tree = ts_node_string(ts_tree_root_node(file.tree.get()));
  std::string out = file.path + "\n" + file.text + "\n" + tree + "\n";
  std::free(tree);
  for (const auto& e : file.errors) out += std::to_string(e.line) + ":" + std::to_string(e.column) + " " + e.detail + "\n";
  return out;
}

std::vector<std::pair<std::string, std::string>> workspace() {
  std::vector<std::pair<std::string, std::string>> texts;
  for (int i = 0; i < 40; ++i) {
    std::string text = "group g" + std::to_string(i) + " {\n";
    for (int k = 0; k < (i % 7) * 25; ++k) text += "  box B" + std::to_string(k) + " { }\n";  // sizes differ
    text += "}\n";
    texts.push_back({"f" + std::to_string(i) + ".sk", text});
  }
  texts.push_back({"broken.sk", "group p {\n  box A {\n    bad { }\n  }\n}\n"});
  texts.push_back({"crlf.sk", "group p {\r\n  box A { }\r\n}\r\n"});
  return texts;
}

/// -jN (REQ-00520-1): the files parsed through an executor of 1, 2, 4 and 8 jobs, many times, come back in the order
/// given and byte for byte what parsing them in one thread gives, a file that does not parse and one in CRLF included.
// @verifies VER-00520-1
TEST(TestParseAll, FilesParsedThroughAnExecutorOfAnyJobsAreWhatOneThreadGives) {
  const auto texts = workspace();
  drift::core::parse::Parser sequential{sketch::language()};
  std::vector<std::string> expected;
  for (const auto& f : sequential.parseAll(texts)) expected.push_back(reading(f));
  for (const std::size_t jobs : {1u, 2u, 4u, 8u}) {
    const auto executor = drift::core::exec::ExecutorFactory::of(jobs);
    drift::core::parse::Parser parser{sketch::language()};
    for (int round = 0; round < 20; ++round) {
      const auto all = parser.parseAll(texts, *executor);
      ASSERT_EQ(all.size(), texts.size());
      for (std::size_t i = 0; i < all.size(); ++i) EXPECT_EQ(reading(all[i]), expected[i]) << jobs << " jobs, " << texts[i].first;
    }
  }
}

/// A file's parse depends on its text and its language alone (CST-00521-1): parsed alone, after other files, by
/// another parser of the same language or on another thread, it is the same, byte for byte.
// @verifies VER-00521-1
TEST(TestParseAll, AFilesParseDependsOnItsTextAndLanguageAlone) {
  const auto texts = workspace();
  const auto& broken = texts[texts.size() - 2];
  drift::core::parse::Parser fresh{sketch::language()};
  const std::string alone = reading(fresh.parseText(broken.first, broken.second));
  drift::core::parse::Parser used{sketch::language()};
  for (const auto& t : texts) used.parseText(t.first, t.second);  // a parser that has read every other file
  EXPECT_EQ(reading(used.parseText(broken.first, broken.second)), alone);
  const auto pool = drift::core::exec::ExecutorFactory::of(4);
  std::vector<std::pair<std::string, std::string>> many(16, broken);  // the same file, on every worker at once
  for (const auto& f : fresh.parseAll(many, *pool)) EXPECT_EQ(reading(f), alone);
}

}  // namespace
