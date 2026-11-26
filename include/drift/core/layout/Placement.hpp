#ifndef DRIFTCORE_LAYOUT_PLACEMENT_HPP
#define DRIFTCORE_LAYOUT_PLACEMENT_HPP

#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "drift/core/layout/Box.hpp"
#include "drift/core/layout/Route.hpp"

namespace drift {
namespace core {
namespace layout {

/// Where an engine placed the boxes of a graph (DS-392), and how its edges run.
struct Placement {
  std::vector<Box> boxes;                ///< where every frame lands, by its number in the order the graph is read
  std::map<std::size_t, Route> routes;   ///< how each edge runs, by its index in the graph; one not placed has none
  std::map<std::string, double> widths;  ///< the width each shelved box's shelves came out at, for a placement to follow
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_PLACEMENT_HPP
