#ifndef DRIFTCORE_LAYOUT_COMPONENT_HPP
#define DRIFTCORE_LAYOUT_COMPONENT_HPP

#include <cstddef>
#include <map>
#include <vector>

#include "drift/core/layout/Band.hpp"
#include "drift/core/layout/Projected.hpp"
#include "drift/core/layout/Waypoint.hpp"

namespace drift {
namespace core {
namespace layout {

/// The layered placement of one connected component (DS-392): nodes get x/y relative to the component.
struct Component {
  static constexpr int source = -1;  ///< the pseudo node above, for an edge that leaves the frame upwards
  static constexpr int sink = -2;    ///< the pseudo node below
  std::vector<int> nodes;            // kid indices; source and sink are pseudo nodes
  std::vector<Projected> edges;
  std::vector<Projected> bows;  // edges that order no layer (DS-525): upper is the from end, lower the to end
  std::map<std::size_t, std::vector<Waypoint>> ways;  // by edge index, upper to lower
  std::map<int, Band> bands;                          // by kid: the gap under its layer
  std::map<int, int> beside;  // by kid: the room its loops take on its right side
  int w = 0;
  int h = 0;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_COMPONENT_HPP
