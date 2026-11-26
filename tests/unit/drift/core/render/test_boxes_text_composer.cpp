#include <gtest/gtest.h>

#include <string>
#include <utility>

#include "driftspec/Palette.hpp"
#include "driftspec/Notation.hpp"
#include "drift/core/render/BoxesTextComposer.hpp"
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

/// A box diagram composed for a terminal (DS-400): every box placed in cells, as the layout places it, and its edge
/// routed; the figure moved keeps where its boxes land.
TEST(TestBoxesTextComposer, EveryBoxIsPlacedInCellsAndAMovedFigureKeepsItsPlaces) {
  const drift::core::render::Metrics m = drift::core::render::Metrics::text(kTheme.measures(drift::core::theme::Sink::text));
  const drift::core::render::IrDocument doc = twoBoxes();
  drift::core::render::Figure figure = drift::core::render::BoxesTextComposer(m, driftspec::notation()).compose(doc, 40);
  ASSERT_EQ(figure.layout.placed.size(), 2u);
  EXPECT_EQ(figure.layout.routes.size(), 1u);
  const drift::core::render::IrDocument bundled = doc.bundled();  // what the layout's places point into
  const drift::core::render::LayoutResult direct = drift::core::render::Layout(m, driftspec::notation()).place(bundled, 40);
  EXPECT_EQ(figure.layout.placed[1].rect.y, direct.placed[1].rect.y);
  const drift::core::render::Figure moved = std::move(figure);
  EXPECT_EQ(moved.layout.placed[0].node, &moved.document().nodes[0]);
  EXPECT_EQ(moved.layout.placed[0].node->label, "Base");
}

}  // namespace
