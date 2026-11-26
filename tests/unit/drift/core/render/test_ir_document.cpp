#include <gtest/gtest.h>

#include <string>

#include "drift/core/render/Ir.hpp"

namespace {

const char* const kTwoParts = R"({"ir":1,"title":"Shop","kind":"class","parts":["front","back"],
  "nodes":[{"id":"p@a::A","kind":"box","label":"A","part":"front"},{"id":"p@b::B","kind":"box","label":"B","part":"back"},
           {"id":"p@a::C","kind":"box","label":"C","part":"front"}],
  "edges":[{"from":"p@a::A","to":"p@a::C","kind":"dependency","label":"uses","part":"front"},
           {"from":"p@a::A","to":"p@a::C","kind":"dependency","label":"calls","part":"front"},
           {"from":"p@b::B","to":"p@b::B","kind":"association","part":"back"}]})";

/// A document is read whole from the JSON of the IR: its title, kind, parts, nodes and edges as written.
TEST(TestIrDocument, ItIsReadWithItsTitleKindPartsNodesAndEdges) {
  const auto doc = drift::core::render::IrDocument::parse(kTwoParts);
  EXPECT_EQ(doc.title, "Shop");
  EXPECT_EQ(doc.kind, "class");
  EXPECT_EQ(doc.parts, (std::vector<std::string>{"front", "back"}));
  ASSERT_EQ(doc.nodes.size(), 3u);
  EXPECT_EQ(doc.nodes[0].id, "p@a::A");
  EXPECT_EQ(doc.nodes[0].part, "front");
  ASSERT_EQ(doc.edges.size(), 3u);
  EXPECT_EQ(doc.edges[1].label, "calls");
}

/// One part of a drawing made of several is a document of its own (DS-245): the nodes and edges that belong to it,
/// under an identity of its own.
TEST(TestIrDocument, APartHoldsWhatBelongsToItUnderItsOwnTitle) {
  const auto front = drift::core::render::IrDocument::parse(kTwoParts).part("front");
  EXPECT_EQ(front.title, "Shop front");
  ASSERT_EQ(front.nodes.size(), 2u);
  EXPECT_EQ(front.nodes[1].id, "p@a::C");
  EXPECT_EQ(front.edges.size(), 2u);
  EXPECT_TRUE(drift::core::render::IrDocument::parse(kTwoParts).part("nowhere").nodes.empty());
}

/// Relations that differ only in their text are drawn as one, their labels one per line; any other stays its own.
TEST(TestIrDocument, RelationsThatDifferOnlyInTheirTextAreBundledAsOne) {
  const auto bundled = drift::core::render::IrDocument::parse(kTwoParts).bundled();
  ASSERT_EQ(bundled.edges.size(), 2u);
  EXPECT_EQ(bundled.edges[0].label, "uses\ncalls");
  EXPECT_EQ(bundled.edges[1].from, "p@b::B");
  EXPECT_EQ(bundled.nodes.size(), 3u);
}

}  // namespace
