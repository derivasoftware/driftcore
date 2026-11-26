#include <gtest/gtest.h>

#include <algorithm>

#include "driftspec/Palette.hpp"
#include "driftspec/Notation.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

/// The style the drawings are written in, made once for the file (DS-393).
const drift::core::theme::Theme kTheme{driftspec::palette()};

using drift::core::render::IrDocument;
using drift::core::render::IrNode;
using drift::core::render::Layout;
using drift::core::render::Metrics;

IrNode box(const std::string& id, const std::string& label, std::vector<std::vector<std::string>> sections = {}) {
  IrNode n;
  n.id = id;
  n.kind = "box";
  n.label = label;
  n.sections = std::move(sections);
  return n;
}

/// The layout of a document in one table of metrics (DS-185).

TEST(TestLayout, ABoxIsAsWideAsItsLongestLineAndAsTallAsItsLines) {
  const Metrics m = Metrics::text(kTheme.measures(drift::core::theme::Sink::text));
  const Layout layout(m, driftspec::notation());
  const auto narrow = layout.sizeOf(box("a", "A"));
  const auto wide = layout.sizeOf(box("b", "B", {{"+ aMuchLongerMemberThanTheName()"}}));
  EXPECT_GT(wide.w, narrow.w);
  EXPECT_EQ(wide.h - narrow.h, m.SECTION_GAP + m.LINE_H);  // one section of one line
}

TEST(TestLayout, EveryNodeIsPlacedAndTheSameDocumentPlacesTheSameWay) {
  IrDocument doc;
  doc.nodes = {box("a", "A"), box("b", "B")};
  const Layout layout(Metrics::svg(kTheme.measures(drift::core::theme::Sink::svg)), driftspec::notation());
  const auto first = layout.place(doc);
  const auto again = layout.place(doc);
  ASSERT_EQ(first.placed.size(), 2u);
  for (size_t i = 0; i < first.placed.size(); ++i) {
    EXPECT_EQ(first.placed[i].rect.x, again.placed[i].rect.x);
    EXPECT_EQ(first.placed[i].rect.y, again.placed[i].rect.y);
  }
}

/// The canvas a layout reports holds the origin and everything it placed and routed, so documents laid out apart can
/// share one frame (DS-524).
TEST(TestLayout, TheBoundsHoldTheOriginAndEveryBoxAndRoute) {
  IrDocument doc;
  doc.nodes = {box("a", "A"), box("b", "B"), box("c", "Ccccccccccccc")};
  drift::core::render::IrEdge e;
  e.from = "a";
  e.to = "b";
  e.kind = "inheritance";
  doc.edges = {e};
  const auto lay = Layout(Metrics::svg(kTheme.measures(drift::core::theme::Sink::svg)), driftspec::notation()).place(doc);
  const drift::core::render::Rect& b = lay.bounds;
  EXPECT_LE(b.x, 0);
  EXPECT_LE(b.y, 0);
  for (const auto& p : lay.placed) {
    EXPECT_GE(p.rect.x, b.x);
    EXPECT_GE(p.rect.y, b.y);
    EXPECT_LE(p.rect.x + p.rect.w, b.x + b.w) << p.node->id;
    EXPECT_LE(p.rect.y + p.rect.h, b.y + b.h) << p.node->id;
  }
  ASSERT_FALSE(lay.routes.empty());
  for (const auto& r : lay.routes)
    for (const auto& pt : r.second.points) {
      EXPECT_LE(pt.x, b.x + b.w);
      EXPECT_LE(pt.y, b.y + b.h);
    }
  // the least such rectangle: some box touches its right side and some its bottom
  int right = 0, bottom = 0;
  for (const auto& p : lay.placed) right = std::max(right, p.rect.x + p.rect.w), bottom = std::max(bottom, p.rect.y + p.rect.h);
  for (const auto& r : lay.routes)
    for (const auto& pt : r.second.points) right = std::max(right, pt.x), bottom = std::max(bottom, pt.y);
  EXPECT_EQ(b.x + b.w, right);
  EXPECT_EQ(b.y + b.h, bottom);
}

}  // namespace
