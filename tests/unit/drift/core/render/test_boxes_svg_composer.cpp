#include <gtest/gtest.h>

#include <string>
#include <utility>

#include "driftspec/Palette.hpp"
#include "driftspec/Notation.hpp"
#include "drift/core/render/BoxesSvgComposer.hpp"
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

/// A box diagram composed for SVG (DS-400): every box placed in pixels, as the layout places it, and its edge routed.
TEST(TestBoxesSvgComposer, EveryBoxIsPlacedInPixelsAsTheLayoutPlacesIt) {
  const drift::core::render::Metrics m = drift::core::render::Metrics::svg(kTheme.measures(drift::core::theme::Sink::svg));
  const drift::core::render::IrDocument doc = twoBoxes();
  const drift::core::render::Figure figure = drift::core::render::BoxesSvgComposer(m, driftspec::notation()).compose(doc, 0);
  ASSERT_EQ(figure.layout.placed.size(), 2u);
  EXPECT_EQ(figure.layout.routes.size(), 1u);
  const drift::core::render::IrDocument bundled = doc.bundled();  // what the layout's places point into
  const drift::core::render::LayoutResult direct = drift::core::render::Layout(m, driftspec::notation()).place(bundled, 0, true);
  for (std::size_t i = 0; i < direct.placed.size(); ++i) {
    EXPECT_EQ(figure.layout.placed[i].node->id, direct.placed[i].node->id);
    EXPECT_EQ(figure.layout.placed[i].rect.x, direct.placed[i].rect.x);
    EXPECT_EQ(figure.layout.placed[i].rect.w, direct.placed[i].rect.w);
  }
  // where a box lands points into the figure's own document
  EXPECT_EQ(figure.layout.placed[0].node, &figure.document().nodes[0]);
}

}  // namespace
