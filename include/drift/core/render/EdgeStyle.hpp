#ifndef DRIFTCORE_RENDER_EDGESTYLE_HPP
#define DRIFTCORE_RENDER_EDGESTYLE_HPP

namespace drift {
namespace core {
namespace render {

/// The tips the core draws at an edge's end (driftcore L5, L6).
enum class EdgeTip {
  none,
  triangle,       ///< hollow, pointing at the end it reaches
  diamondFilled,  ///< filled, sitting on the end
  diamond,        ///< hollow, sitting on the end
  arrow           ///< filled, pointing at the end it reaches
};

/// How an edge of one kind is drawn, as the language's Notation says (driftcore L5, L6).
struct EdgeStyle {
  EdgeTip svg = EdgeTip::none;    ///< its tip in SVG
  EdgeTip text = EdgeTip::arrow;  ///< its tip in text
  bool dashed = false;            ///< its line in text is dashed (SVG dashes by the stylesheet)
  bool hierarchy = false;         ///< it goes up a hierarchy: the layout puts its target above its source
  bool atSource = false;          ///< its tip sits on its source, the whole that holds the other end
  bool bothEnds = false;          ///< it has its tip at each end, the one at its source pointing out of it (DS-524)
  bool outsideLayers = false;     ///< it orders no layer (a symmetric relation), routed between them anyway (DS-525)
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_EDGESTYLE_HPP
