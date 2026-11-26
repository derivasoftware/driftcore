#ifndef DRIFTCORE_LAYOUT_DIVIDERPLACE_HPP
#define DRIFTCORE_LAYOUT_DIVIDERPLACE_HPP

#include <cstddef>

namespace drift {
namespace core {
namespace layout {

/// Where an else of a frame lands (DS-464): which of the frame's elses it is, and the y of its line.
struct DividerPlace {
  std::size_t index = 0;
  int y = 0;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_DIVIDERPLACE_HPP
