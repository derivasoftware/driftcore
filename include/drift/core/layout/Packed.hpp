#ifndef DRIFTCORE_LAYOUT_PACKED_HPP
#define DRIFTCORE_LAYOUT_PACKED_HPP

#include <utility>
#include <vector>

namespace drift {
namespace core {
namespace layout {

/// A frame packed (DS-389): its size and where each of its children sits, from its top left corner, its ports after
/// its kids. What the packer works out before it says where everything lands.
struct Packed {
  double w = 0;
  double h = 0;
  std::vector<std::pair<double, double>> at;
  std::vector<Packed> kids;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_PACKED_HPP
