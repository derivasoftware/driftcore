#ifndef DRIFTCORE_LAYOUT_EDGE_HPP
#define DRIFTCORE_LAYOUT_EDGE_HPP

#include <cstddef>

namespace drift {
namespace core {
namespace layout {

/// An edge between two boxes (DS-392), by their numbers in the order the graph is read, for an engine that layers
/// the boxes along it and routes it. An engine reads geometry only: whether the edge points up, its from box below its
/// to box. An end that is no box of the graph is `none`, and the edge is left unplaced.
struct Edge {
  static constexpr std::size_t none = static_cast<std::size_t>(-1);
  std::size_t from = none;
  std::size_t to = none;
  bool upward = false;  ///< the to box sits above the from box: a base above what inherits from it
  /// it orders the layers; one that does not (a symmetric relation) still joins its ends' component, crosses the
  /// layers between them like a long edge and is routed, but bends no hierarchy (DS-525)
  bool layers = true;
  double room = 0;  ///< what its label takes beside a box, when it joins the box with itself
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_EDGE_HPP
