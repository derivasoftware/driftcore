#ifndef DRIFTCORE_LAYOUT_LANEPLACE_HPP
#define DRIFTCORE_LAYOUT_LANEPLACE_HPP

namespace drift {
namespace core {
namespace layout {

/// Where a lane lands (DS-464): its centre and the width of its head, in the sink's units.
struct LanePlace {
  int centre = 0;
  int head = 0;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_LANEPLACE_HPP
