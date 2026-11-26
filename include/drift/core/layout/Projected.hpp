#ifndef DRIFTCORE_LAYOUT_PROJECTED_HPP
#define DRIFTCORE_LAYOUT_PROJECTED_HPP

#include <cstddef>

namespace drift {
namespace core {
namespace layout {

/// An edge projected onto the kids of a frame (DS-392): which kid is drawn above which.
struct Projected {
  int upper = 0;
  int lower = 0;
  std::size_t edge = 0;  ///< index in the document, or SIZE_MAX for a pseudo edge
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_PROJECTED_HPP
