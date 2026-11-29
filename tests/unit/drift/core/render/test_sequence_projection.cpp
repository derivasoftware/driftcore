#include <map>
#include <gtest/gtest.h>

#include <string>

#include "sketch/Notation.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/SequenceProjection.hpp"

namespace {

drift::core::render::IrNode node(const std::string& id, const std::string& kind, const std::string& label, const std::string& classifier) {
  drift::core::render::IrNode n;
  n.id = id;
  n.kind = kind;
  n.label = label;
  n.classifier = classifier;
  return n;
}

drift::core::render::IrEdge message(const std::string& from, const std::string& to, const std::string& label, int order) {
  drift::core::render::IrEdge e;
  e.from = from;
  e.to = to;
  e.kind = "message";
  e.label = label;
  e.order = order;
  return e;
}

/// A sequence as the layout's graph (DS-464): its lifelines as lanes, its messages in the order of their rows, its
/// frames as blocks, and what each stands for kept beside it in the same order.
TEST(TestSequenceProjection, TheLifelinesMessagesAndFramesBecomeTheGraphInOrder) {
  drift::core::render::IrDocument doc;
  drift::core::render::IrNode alt = node("f0", "frame", "alt ready", "alt");
  alt.span = {0, 1};
  alt.dividers = {{1, "else"}};
  doc.nodes = {node("a", "lifeline", "User", "actor"), alt, node("b", "lifeline", "Shop", "participant")};
  doc.edges = {message("b", "b", "check()", 1), message("a", "b", "buy()", 0), message("a", "nobody", "lost()", 2)};
  const drift::core::render::SequenceProjection p(doc, sketch::notation());
  const drift::core::layout::SequenceGraph& g = p.graph();
  ASSERT_EQ(g.lanes.size(), 2u);
  EXPECT_TRUE(g.lanes[0].actor);
  EXPECT_EQ(g.lanes[1].labelLength, 4u);
  EXPECT_EQ(p.lanes()[1]->id, "b");
  ASSERT_EQ(g.messages.size(), 2u);  // a message to no lifeline is not drawn
  EXPECT_EQ(g.messages[0].row, 0);   // by row
  EXPECT_EQ(g.messages[0].from, 0u);
  EXPECT_EQ(g.messages[1].from, g.messages[1].to);
  EXPECT_EQ(p.messages()[1]->label, "check()");
  ASSERT_EQ(g.blocks.size(), 1u);
  EXPECT_EQ(g.blocks[0].classifierLength, 3u);
  ASSERT_EQ(g.blocks[0].dividers.size(), 1u);
  EXPECT_EQ(g.blocks[0].dividers[0], 1);
  EXPECT_EQ(p.blocks()[0]->id, "f0");
}

/// The lanes by id are handed over once (DS-464): what laneOf showed is taken, and the projection keeps none after.
TEST(TestSequenceProjection, TheLanesByIdAreHandedOverOnce) {
  drift::core::render::IrDocument doc;
  doc.nodes = {node("a", "lifeline", "User", "actor"), node("b", "lifeline", "Shop", "participant")};
  drift::core::render::SequenceProjection p(doc, sketch::notation());
  EXPECT_EQ(p.laneOf().at("b"), 1u);
  const std::map<std::string, std::size_t> lanes = p.takeLaneOf();
  EXPECT_EQ(lanes, (std::map<std::string, std::size_t>{{"a", 0u}, {"b", 1u}}));
  EXPECT_TRUE(p.laneOf().empty());
}

}  // namespace
