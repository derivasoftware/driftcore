#ifndef DRIFTCORE_LAYOUT_ROUTING_HPP
#define DRIFTCORE_LAYOUT_ROUTING_HPP

#include <cstddef>
#include <map>
#include <set>
#include <utility>
#include <vector>

#include "drift/core/layout/Band.hpp"
#include "drift/core/layout/Rect.hpp"
#include "drift/core/layout/Waypoint.hpp"

namespace drift {
namespace core {
namespace layout {

/// What a router is given (DS-392): where every box landed and what the layering leaves for the edges, all in whole
/// units: the points a long edge passes between the layers, and the gap under each box's layer. Nothing in it says
/// how a route is to be drawn.
struct Routing {
  std::vector<Rect> boxes;                            ///< by box, as the engine numbers them
  std::vector<int> rooms;                             ///< by edge: what the label of a loop takes beside it; none is 0
  std::vector<std::pair<int, int>> ends;              ///< by edge: the boxes it joins, from and to, or -1
  std::map<std::size_t, std::vector<Waypoint>> ways;  ///< by edge: the points a long edge passes, upper to lower
  std::map<int, Band> bands;                          ///< by box: the gap under its layer
  std::set<std::size_t> outside;                      ///< the edges that order no layer (DS-525)
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_ROUTING_HPP
