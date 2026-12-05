#ifndef DRIFTCORE_RENDER_FIGURE_HPP
#define DRIFTCORE_RENDER_FIGURE_HPP

#include <optional>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/render/SequenceLayout.hpp"
#include "drift/core/render/TableLayout.hpp"

namespace drift {
namespace core {
namespace render {

/// A diagram composed (DS-400): the document it draws and where each of its nodes and routes lands, or its lanes, rows
/// and frames when it is a sequence, measured with the metrics of the technology that draws it. A drawing draws a
/// figure and places nothing. When composing makes a document of its own (a box diagram bundles what a closed box
/// holds) the figure owns it; otherwise it refers to the document it was composed from, which outlives it, as a
/// description refers to its document. Where a node lands points into that document, so a figure is moved and never
/// copied.
struct Figure {
  IrDocument owned;                        ///< the document composing made, when it made one
  const IrDocument* source = nullptr;      ///< the document composed from, when it is drawn as it is
  LayoutResult layout;                     ///< where each node of the document lands, and each route
  std::optional<SequenceLayout> sequence;  ///< where a sequence's lanes, rows and frames land, when the figure is one
  std::optional<TableLayout> table;        ///< where a table's columns, rows and lines land, when the figure is one
  /// The frame a box drawing is drawn in, when its caller gives one (DS-549): several documents drawn with one canvas,
  /// the union of their layouts' bounds (LayoutResult::bounds), share one frame whatever each draws. None: the drawing
  /// is framed by what it draws, as always.
  std::optional<Rect> canvas;
  /// The width a box drawing in a terminal keeps within, when its caller gives one (DS-908): a label too long for it
  /// is wrapped. 0: none.
  int width = 0;

  Figure() = default;
  Figure(const Figure&) = delete;
  Figure(Figure&&) = default;

  /// The document the figure draws: the one it was composed from, or the one composing made.
  const IrDocument& document() const { return source ? *source : owned; }
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_FIGURE_HPP
