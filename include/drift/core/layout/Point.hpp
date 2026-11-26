#ifndef DRIFTCORE_LAYOUT_POINT_HPP
#define DRIFTCORE_LAYOUT_POINT_HPP

namespace drift {
namespace core {
namespace layout {

/// A point of the layered engine, in whole units (DS-392).
struct Point {
  int x = 0;
  int y = 0;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_POINT_HPP
