#ifndef DRIFTCORE_LAYOUT_ORTHOGONALROUTER_HPP
#define DRIFTCORE_LAYOUT_ORTHOGONALROUTER_HPP

#include "drift/core/layout/IRouter.hpp"
#include "drift/core/layout/Point.hpp"
#include "drift/core/layout/Spacing.hpp"

namespace drift {
namespace core {
namespace layout {

/// Routes orthogonal through the layers (DS-185, DS-392): anchors spread along the sides, a long edge down the
/// channels of its waypoints, and every horizontal jog a lane of its own in the gap it turns in, the jogs of a gap in
/// the order they come from. A box's relation with itself goes out by its right side and back.
class OrthogonalRouter : public IRouter {
 public:
  explicit OrthogonalRouter(const Spacing& spacing);
  std::map<std::size_t, Route> route(const Routing& routing) const override;
  bool lanes() const override { return true; }

 private:
  /// Whether a box other than f and t sits between them in one row (DS-525): an edge that orders no layer between
  /// them then goes round underneath.
  /// How many boxes an edge from top to bottom passes when it jogs in the band [jogTop, jogBottom]: its two legs and
  /// its jog, the boxes at its ends f and t and the frames round them aside (DS-1086).
  static int crossed(const Routing& routing, int f, int t, Point top, Point bottom, int jogTop, int jogBottom);
  static bool blocked(const std::vector<Rect>& boxes, int f, int t);

  Spacing spacing_;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_ORTHOGONALROUTER_HPP
