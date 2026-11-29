#ifndef DRIFTCORE_LAYOUT_POSITIONER_HPP
#define DRIFTCORE_LAYOUT_POSITIONER_HPP

#include <vector>

#include "drift/core/layout/Component.hpp"
#include "drift/core/layout/Layering.hpp"
#include "drift/core/layout/Rect.hpp"
#include "drift/core/layout/Spacing.hpp"

namespace drift {
namespace core {
namespace layout {

/// Places a layered component (DS-370, DS-392): each layer as tall as its tallest node with lanes in the gap under it,
/// every node pulled under its neighbours without overlapping, a layer wider than the room given wrapped onto further
/// lines, and the gaps left only the lanes their turning edges need.
class Positioner {
 public:
  /// `lanes`: whether the gaps hold a lane for every edge that turns in them, as an orthogonal router needs (DS-443);
  /// when not, every gap keeps the spacing's height.
  Positioner(const Spacing& spacing, bool lanes);
  /// Works out where each node of `layering` goes, `available` wide at most (0 is unbounded).
  void place(Layering& layering, int available) const;
  /// Writes where the real nodes went into `rel`, the component's size, its bands and the waypoints of its long edges.
  void apply(Layering& layering, Component& c, std::vector<Rect>& rel) const;

 private:
  /// Places the nodes of a layering whose nodes each have a lane (DS-664): every lane a column as wide as its widest
  /// row and its least, side by side, each row's nodes of a lane centred in its column. Writes x and the columns.
  void columns(Layering& layering) const;

  Spacing spacing_;
  bool lanes_;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_POSITIONER_HPP
