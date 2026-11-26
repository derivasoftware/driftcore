#include <gtest/gtest.h>

#include "driftspec/Palette.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/render/TableComposer.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

drift::core::render::IrDocument order() {
  drift::core::render::IrDocument doc;
  doc.title = "TB_Order";
  drift::core::render::IrTable t;
  t.corner = "Order";
  t.columns = {"Open", "Paid"};
  drift::core::render::IrRow pay;
  pay.label = "pay";
  pay.cells = {{"Paid", "jump", ""}, {"", "none", ""}};
  drift::core::render::IrRow cancel;
  cancel.label = "cancel";
  cancel.cells = {{"Cancelled", "jump", ""}, {"Desk::rush", "against", ""}};
  t.rows = {pay, cancel};
  doc.table = t;
  return doc;
}

const drift::core::theme::Theme kTheme{driftspec::palette()};

/// A table composed for a sink (DS-464): its columns, rows and lines placed, the svg's in pixels, a terminal's in cells
/// with its marks written.
TEST(TestTableComposer, TheColumnsRowsAndLinesAreComposedForTheSink) {
  const drift::core::render::IrDocument doc = order();
  const drift::core::render::Figure svg = drift::core::render::TableComposer(drift::core::render::Metrics::svg(kTheme.measures(drift::core::theme::Sink::svg))).compose(doc, 0);
  ASSERT_TRUE(svg.table.has_value());
  EXPECT_EQ(svg.table->columnWidth.size(), 3u);
  EXPECT_EQ(svg.table->headHeight, 38);
  ASSERT_EQ(svg.table->cells.size(), 2u);
  EXPECT_EQ(svg.table->cells[1][1], (std::vector<std::string>{"Desk::rush"}));
  EXPECT_EQ(&svg.document(), &doc);
  const drift::core::render::Figure text =
      drift::core::render::TableComposer(drift::core::render::Metrics::text(kTheme.measures(drift::core::theme::Sink::text))).compose(doc, 0);
  EXPECT_EQ(text.table->cells[1][1], (std::vector<std::string>{"! Desk::rush"}));
  EXPECT_EQ(text.table->cells[0][1], (std::vector<std::string>{"\xC2\xB7"}));
  EXPECT_EQ(text.table->padX, 2);
}

}  // namespace
