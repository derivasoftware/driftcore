#ifndef DRIFTCORE_RENDER_SVG_HPP
#define DRIFTCORE_RENDER_SVG_HPP

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Figure.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/theme/Theme.hpp"

namespace drift {
namespace core {
namespace render {

struct EdgeMarkup;

/// Emits the SVG of a laid-out document: the same stable ids, CSS classes,
/// tokens and markers as plantuml-render's engine, so a host page styles
/// both the same way and a drawing from either engine is comparable.
class Svg {
 public:
  /// Draws in `theme`: its measures size the text and its stylesheets go into every drawing (DS-393). It reads the
  /// language's words by `notation`, which outlives it (driftcore L4 to L7).
  Svg(const theme::Theme& theme, const Notation& notation);
  // a temporary is refused: this keeps a reference to it (DS-864)
  Svg(const theme::Theme& theme, const Notation&& notation) = delete;

  /// `maxWidth` in pixels (0 = unbounded): the drawing wraps to it.
  std::string render(const IrDocument& doc, int maxWidth = 0) const;
  /// A figure composed for SVG (DS-400): drawn as it is placed, nothing placed here.
  std::string draw(const Figure& figure) const;

 private:
  /// FNV-1a of the title in base 36, as shared.ts idPrefix: several SVGs share one page.
  static std::string idPrefix(const std::string& title);
  /// The arrowheads and diamonds every drawing defines once, their ids under `px`.
  static std::string markers(const std::string& px);
  /// The same, each turned round for the source of an edge with a tip at each end, ids ending in -start (DS-524).
  static std::string startMarkers(const std::string& px);
  /// Split on top-level commas: generics and parentheses stay whole.
  static std::vector<std::string> splitParams(const std::string& text);
  /// A type as the engine colours it.
  static std::string typed(const std::string& type);
  /// One member line of `ds render` (`+ abstract run(model: Model) -> list<Finding>`,
  /// `- items: list<T> = 0`) tokenised into the engine's syntax-coloured tspans.
  static std::pair<std::string, std::string> memberMarkup(const std::string& line);
  /// Where a label the router did not place starts (DS-863): beside the middle of the segment Route::labelSegment
  /// chooses, a `loop`'s a little lower. One place for the drawing and for the canvas that must hold it.
  static Point besideTheMiddle(const std::vector<Point>& points, bool loop);
  /// How wide the widest of `lines` is written as a label or a container's name: 11 px text (DS-891).
  int labelWidth(const std::vector<std::string>& lines) const;
  int nameWidth(const std::string& name) const;
  /// A number written in whole pixels.
  static std::string num(int v) { return std::to_string(v); }
  /// A position computed in doubles, drawn in whole pixels.
  static std::string num(double v) { return num(static_cast<int>(v)); }
  /// A box, a container or a note where the layout placed it, in the pixel metrics.
  std::string emitNode(const Placed& p, const std::string& px) const;
  /// An edge along its route: its path, and its label apart.
  /// `spot`: where the label of an edge the router left unplaced starts, clear of the boxes (DS-868); none for a loop's,
  /// which goes beside its middle.
  EdgeMarkup emitEdge(const IrEdge& e, const Route& route, const std::string& px, const std::optional<Point>& spot) const;
  /// The id of the marker an SVG tip is drawn with (markers() defines each), "" for none.
  static std::string markerOf(EdgeTip tip);
  /// A node's or an edge's named references as data-ref-<key> attributes.
  static std::string dataAttrs(const std::map<std::string, std::string>& refs);
  /// A sequence: lifelines as lanes, messages as rows, and its interaction in the SVG. The drawing carries its own
  /// usability: a tooltip on everything, links by identity (a lifeline to its class, a message to the behaviour it
  /// expands to), focus on hover, and expansions that fold on click with every row below moving up. A small script is
  /// embedded so this works wherever the SVG is inline or opened on its own; as an <img> it is simply static.
  std::string sequenceSvg(const Figure& figure) const;
  /// A drawing that is a table (DS-251): the headings across and down, and each cell drawn by its kind.
  std::string tableSvg(const Figure& figure) const;
  /// Several drawings in one (DS-245): each keeps its own drawing and is placed beside the last, or under it when
  /// the width asked for does not hold them side by side. Each is a nested svg that says which part it is.
  static std::string besideEachOther(const std::vector<std::pair<std::string, std::string>>& drawings, int maxWidth);

  static const char* const kSeqScript;
  /// What the theme's sequence writer writes, or the reason it cannot: a language that draws no sequence (causa)
  /// hands a palette without the frame tokens, and draws its graphs all the same.
  static std::pair<std::string, std::string> sequenceStyleOf(const theme::Theme& theme);

  const Metrics metrics_;
  const Notation& notation_;
  const std::string style_;          ///< the stylesheet every drawing carries, written from the theme
  /// What a sequence adds to the stylesheet, and why the theme cannot draw a sequence when it cannot (then the
  /// first is empty).
  const std::pair<std::string, std::string> sequence_;
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_SVG_HPP
