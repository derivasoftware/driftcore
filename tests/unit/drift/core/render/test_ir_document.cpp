#include <gtest/gtest.h>

#include <stdexcept>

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

/// JSON of another shape is refused in words of the render IR (REQ-00845-1); a text that is not JSON stays a parse_error.
TEST(TestIrDocumentShape, JsonThatIsNoRenderIrIsRefusedInItsOwnWords) {
  const auto said = [](const char* json) -> std::string {
    try {
      (void)drift::core::render::IrDocument::parse(json);
    } catch (const std::invalid_argument& e) {
      return e.what();
    }
    return "";
  };
  for (const char* json : {"[]", "3", "null", R"({"nodes":[3]})", R"({"nodes":{}, "edges":[[]]})", R"({"nodes":[{"id":"a","abstract":"yes"}]})",
                           R"({"parts":[1]})", R"({"table":[]})", R"({"nodes":[{"id":"a","span":["x","y"]}]})",
                           R"({"nodes":[{"id":"a","sections":[[1]]}]})", R"({"edges":[{"from":"a","order":"one"}]})"}) {
    const std::string message = said(json);
    EXPECT_EQ(message.rfind("not a render-IR drawing: ", 0), 0u) << json << " -> " << message;
    EXPECT_EQ(message.find("json.exception"), std::string::npos) << message;
  }
  EXPECT_EQ(said(R"({"nodes":[{"id":"a"}]})"), "");
}

/// A closed frame names the lifelines it stands over (DS-1024): read in the order written; a frame that names none has
/// none, as every frame written before.
TEST(TestIrDocument, AClosedFrameIsReadWithTheLifelinesItStandsOver) {
  const auto doc = drift::core::render::IrDocument::parse(R"({"ir":1,"kind":"sequence","nodes":[
    {"id":"r","kind":"frame","classifier":"ref","label":"ref SEQ_X","span":[0,0],"over":["b","a"]},
    {"id":"f","kind":"frame","classifier":"alt","label":"alt","span":[0,0]}],"edges":[]})");
  ASSERT_EQ(doc.nodes.size(), 2u);
  EXPECT_EQ(doc.nodes[0].over, (std::vector<std::string>{"b", "a"}));
  EXPECT_TRUE(doc.nodes[1].over.empty());
}

}  // namespace
