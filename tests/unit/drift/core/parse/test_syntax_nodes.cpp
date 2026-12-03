#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>

#include "drift/core/parse/Parser.hpp"
#include "drift/core/parse/SyntaxNodes.hpp"
#include "sketch/Language.hpp"

namespace {

using drift::core::parse::SyntaxNodes;

/// The nodes of a tree read in one walk (DS-813) say what tree-sitter says of each: its parent, its sibling, its children.
TEST(TestSyntaxNodes, EachNodeKnowsWhatTreeSitterSaysOfIt) {
  drift::core::parse::Parser parser{sketch::language()};
  const auto file = parser.parseText("x.sk", "group a {\n  box A {\n    k: v\n  }\n  box B { }\n}\n");
  const SyntaxNodes nodes(ts_tree_root_node(file.tree.get()));
  EXPECT_EQ(nodes.parent(0), SyntaxNodes::none);
  EXPECT_FALSE(nodes.errorBefore(1000));
  std::size_t seen = 0;
  for (std::size_t i = 0, end = 1; i < end; ++i, ++seen) {
    ASSERT_EQ(nodes.children(i).size(), ts_node_child_count(nodes.node(i)));
    for (std::uint32_t k = 0; k < nodes.children(i).size(); ++k) {
      const std::size_t child = nodes.children(i)[k];
      end = std::max(end, child + 1);
      EXPECT_EQ(nodes.parent(child), i);
      EXPECT_TRUE(ts_node_eq(nodes.node(child), ts_node_child(nodes.node(i), k)));
      EXPECT_EQ(nodes.before(child), k == 0 ? SyntaxNodes::none : nodes.children(i)[k - 1]);
    }
  }
  EXPECT_GT(seen, 10u);
}

/// What an error asks: whether one ended before a byte, how many boxes the text left open there, and the last whole node
/// before it at a level.
TEST(TestSyntaxNodes, AByteKnowsTheErrorsAndTheBoxesBeforeIt) {
  drift::core::parse::Parser parser{sketch::language()};
  const std::string text = "group a {\n  bx A { }\n  box B { }\n}\n";
  const auto file = parser.parseText("x.sk", text);
  const SyntaxNodes nodes(ts_tree_root_node(file.tree.get()));
  const auto at = [&text](const std::string& word) { return static_cast<std::uint32_t>(text.find(word)); };
  EXPECT_FALSE(nodes.errorBefore(at("bx A")));
  EXPECT_TRUE(nodes.errorBefore(at("box B")));
  EXPECT_EQ(nodes.depthBefore(0), 0);
  EXPECT_EQ(nodes.depthBefore(at("bx A")), 1);
  EXPECT_EQ(nodes.lastBefore(0, 0), SyntaxNodes::none);
  const std::size_t group = nodes.lastBefore(0, at("box B"));
  ASSERT_NE(group, SyntaxNodes::none);
  EXPECT_TRUE(nodes.isBox(group));
  EXPECT_FALSE(nodes.isError(group));
}

}  // namespace
