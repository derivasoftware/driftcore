#ifndef DRIFTCORE_LAYOUT_BLOCKPLACE_HPP
#define DRIFTCORE_LAYOUT_BLOCKPLACE_HPP

#include <vector>

#include "drift/core/layout/DividerPlace.hpp"

namespace drift {
namespace core {
namespace layout {

/// Where a frame lands (DS-464): its four sides, and its elses that fall within the rows drawn.
struct BlockPlace {
  int top = 0;
  int bottom = 0;
  int left = 0;
  int right = 0;
  std::vector<DividerPlace> dividers;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_BLOCKPLACE_HPP
