#include <gtest/gtest.h>

#include <string>
#include <utility>

#include "driftspec/Palette.hpp"
#include "drift/core/render/Figure.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

/// The style the drawings are written in, made once for the file (DS-393).
const drift::core::theme::Theme kTheme{driftspec::palette()};

drift::core::render::IrNode box(const std::string& id, const std::string& label) {
  drift::core::render::IrNode n;
  n.id = id;
  n.kind = "box";
  n.label = label;
  return n;
}

/// Two boxes, the second inheriting from the first.
drift::core::render::IrDocument twoBoxes() {
  drift::core::render::IrDocument doc;
  doc.nodes = {box("a", "Base"), box("b", "Derived")};
  drift::core::render::IrEdge e;
  e.from = "b";
  e.to = "a";
  e.kind = "inheritance";
  doc.edges = {e};
  return doc;
}

/// A figure (DS-400): an empty one has no document and places nothing, and a moved one keeps where its nodes land.
TEST(TestFigure, AFigureIsMovedWithWhereItsNodesLand) {
  drift::core::render::Figure figure;
  EXPECT_TRUE(figure.document().nodes.empty());
  EXPECT_TRUE(figure.layout.placed.empty());
  figure.owned = twoBoxes();
  figure.layout.placed.push_back({&figure.owned.nodes[1], drift::core::render::Rect{1, 2, 3, 4}});
  const drift::core::render::Figure moved = std::move(figure);
  ASSERT_EQ(moved.layout.placed.size(), 1u);
  EXPECT_EQ(moved.layout.placed[0].node, &moved.document().nodes[1]);
  EXPECT_EQ(moved.layout.placed[0].rect.w, 3);
}

/// A figure drawn as its document is refers to that document instead of a copy of it (DS-400).
TEST(TestFigure, AFigureComposedFromADocumentItDrawsAsItIsRefersToIt) {
  const drift::core::render::IrDocument doc = twoBoxes();
  drift::core::render::Figure figure;
  figure.source = &doc;
  EXPECT_EQ(&figure.document(), &doc);
  EXPECT_TRUE(figure.owned.nodes.empty());
}

}  // namespace
