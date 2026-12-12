#ifndef DRIFTCORE_LAYOUT_LEGSPAN_HPP
#define DRIFTCORE_LAYOUT_LEGSPAN_HPP

#include <cstddef>

namespace drift {
namespace core {
namespace layout {

/// A vertical leg of an edge, as far as it surely runs before its jog rows are set (DS-1086, DS-1101): the edge and
/// the span of y it covers; legs are kept by their x.
struct LegSpan {
  std::size_t edge = 0;
  int y0 = 0;
  int y1 = 0;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_LEGSPAN_HPP
