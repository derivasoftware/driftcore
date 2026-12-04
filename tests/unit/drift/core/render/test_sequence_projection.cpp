#include <map>
#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <utility>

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

/// A wrong row is refused before it indexes anything, with an error that says which (REQ-00840-1): a message with no
/// order (-1) or past the edges, a frame's end or a divider where no message is drawn, a frame that ends before it starts.
TEST(TestSequenceProjection, ARowThatIsNoPlaceInTheDocumentIsRefused) {
  // three edges, the second to no lifeline: the rows drawn are 0 and `last`; "" when the sequence is projected
  const auto refused = [](int last, std::pair<int, int> span, int divider) -> std::string {
    drift::core::render::IrDocument doc;
    drift::core::render::IrNode alt = node("f0", "frame", "alt ready", "alt");
    alt.span = span;
    alt.dividers = {{divider, "else"}};
    doc.nodes = {node("a", "lifeline", "User", "actor"), node("b", "lifeline", "Shop", "participant"), alt};
    doc.edges = {message("a", "b", "buy()", 0), message("a", "nobody", "lost()", 1), message("a", "b", "pay()", last)};
    try {
      const drift::core::render::SequenceProjection p(doc, sketch::notation());
    } catch (const std::invalid_argument& e) {
      return e.what();
    }
    return "";
  };
  EXPECT_EQ(refused(2, {0, 2}, 2), "");
  EXPECT_EQ(refused(2, {-1, 2}, 7), "");  // a frame with no start is not drawn, as before
  EXPECT_EQ(refused(-1, {0, 0}, 0), "a message of a sequence is at row -1, and its document has 3 edges");
  EXPECT_EQ(refused(3, {0, 0}, 0), "a message of a sequence is at row 3, and its document has 3 edges");
  EXPECT_EQ(refused(2000000000, {0, 0}, 0), "a message of a sequence is at row 2000000000, and its document has 3 edges");
  EXPECT_EQ(refused(2, {1, 2}, 2), "the start of a frame of a sequence is at row 1, where it draws no message");
  EXPECT_EQ(refused(2, {0, 5}, 2), "the end of a frame of a sequence is at row 5, where it draws no message");
  EXPECT_EQ(refused(2, {0, 2}, 1), "a divider of a frame of a sequence is at row 1, where it draws no message");
  EXPECT_EQ(refused(2, {0, 2}, 9), "a divider of a frame of a sequence is at row 9, where it draws no message");
  EXPECT_EQ(refused(2, {0, 2}, -1), "a divider of a frame of a sequence is at row -1, where it draws no message");
  EXPECT_EQ(refused(2, {2, 0}, 2), "a frame of a sequence ends before it starts");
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
