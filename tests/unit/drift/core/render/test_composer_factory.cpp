#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <utility>

#include "driftspec/Palette.hpp"
#include "driftspec/Notation.hpp"
#include "drift/core/render/BoxesSvgComposer.hpp"
#include "drift/core/render/BoxesTextComposer.hpp"
#include "drift/core/render/ComposerFactory.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/render/SequenceComposer.hpp"
#include "drift/core/render/TableComposer.hpp"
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

/// The one place that names the composers (DS-400), by kind and technology.
TEST(TestComposerFactory, EachKindAndTechnologyHasItsComposerAndAnyOtherIsRefused) {
  const drift::core::render::Metrics m = drift::core::render::Metrics::svg(kTheme.measures(drift::core::theme::Sink::svg));
  const auto svg = drift::core::render::ComposerFactory::of("boxes", "svg", m, driftspec::notation());
  EXPECT_NE(dynamic_cast<const drift::core::render::BoxesSvgComposer*>(svg.get()), nullptr);
  const auto text = drift::core::render::ComposerFactory::of("boxes", "text", m, driftspec::notation());
  EXPECT_NE(dynamic_cast<const drift::core::render::BoxesTextComposer*>(text.get()), nullptr);
  EXPECT_THROW(drift::core::render::ComposerFactory::of("boxes", "png", m, driftspec::notation()), std::invalid_argument);
  const auto sequenceSvg = drift::core::render::ComposerFactory::of("sequence", "svg", m, driftspec::notation());
  EXPECT_NE(dynamic_cast<const drift::core::render::SequenceComposer*>(sequenceSvg.get()), nullptr);
  const auto sequenceText = drift::core::render::ComposerFactory::of("sequence", "text", m, driftspec::notation());
  EXPECT_NE(dynamic_cast<const drift::core::render::SequenceComposer*>(sequenceText.get()), nullptr);
  const auto table = drift::core::render::ComposerFactory::of("table", "text", m, driftspec::notation());
  EXPECT_NE(dynamic_cast<const drift::core::render::TableComposer*>(table.get()), nullptr);
  EXPECT_THROW(drift::core::render::ComposerFactory::of("table", "png", m, driftspec::notation()), std::invalid_argument);
}

}  // namespace
