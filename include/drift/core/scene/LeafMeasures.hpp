#ifndef DRIFTCORE_SCENE_LEAFMEASURES_HPP
#define DRIFTCORE_SCENE_LEAFMEASURES_HPP

namespace drift {
namespace core {
namespace scene {

/// How a tool sizes a box that holds rows, a unit or an interface (DS-1334): its head, its rows and its bounds.
struct LeafMeasures {
  double head = 22;   ///< from the top of the box to its first row
  double step = 11;   ///< from one row to the next
  double rowH = 11;   ///< a row's height
  double inset = 0;   ///< a row's room on either side, in a box of fixed width
  double pad = 6;     ///< below the last row
  double minW = 150;  ///< the narrowest the box is
  double maxW = 430;  ///< the widest the box is
  double minH = 0;    ///< the shortest the box is
  double fixedW = 0;  ///< above 0, the box's width whatever it holds
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_LEAFMEASURES_HPP
