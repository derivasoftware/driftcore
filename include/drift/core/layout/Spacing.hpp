#ifndef DRIFTCORE_LAYOUT_SPACING_HPP
#define DRIFTCORE_LAYOUT_SPACING_HPP

namespace drift {
namespace core {
namespace layout {

/// How the jogs of one gap share rows (DS-352, REQ-01500-1): PerDirection keeps those heading left and those heading
/// right apart, each in the order in which their legs do not cross; FewestRows packs them into the fewest rows.
enum class JogPacking { PerDirection, FewestRows };

/// The room the layered engine leaves (DS-392), in the units of the drawing: pixels for an SVG, cells for text.
struct Spacing {
  int channel = 8;           ///< the width of the channel a long edge runs down; a container is never narrower than eight
  int gapX = 40;             ///< between two boxes of a layer
  int gapY = 56;             ///< between two layers, at least
  int lane = 12;             ///< one row of jogs in the gap between two layers; jogs that do not overlap share one
  int lanePad = 20;          ///< air above the first lane and below the last
  int containerPad = 18;     ///< around what a container holds
  int containerLabelH = 22;  ///< the height of a container's label
  double aspect = 1.6;       ///< the width over height the components of a container are packed towards
  JogPacking jogPacking = JogPacking::PerDirection;  ///< how the jogs of a gap share rows (DS-352)
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_SPACING_HPP
