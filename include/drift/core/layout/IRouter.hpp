#ifndef DRIFTCORE_LAYOUT_IROUTER_HPP
#define DRIFTCORE_LAYOUT_IROUTER_HPP

#include <cstddef>
#include <map>
#include <vector>

#include "drift/core/layout/Route.hpp"
#include "drift/core/layout/Routing.hpp"

namespace drift {
namespace core {
namespace layout {

/// How the edges of a layered drawing run (DS-392): one way of routing, given where the boxes landed and what the
/// layering leaves. The layered engine is handed one; RouterFactory names them.
class IRouter {
 public:
  virtual ~IRouter() = default;
  /// The route of each edge, by edge; an edge without a route has none. Its points are whole units.
  virtual std::map<std::size_t, Route> route(const Routing& routing) const = 0;
  /// Whether its routes need a lane of their own for every jog in the gap between two layers (DS-443): when not,
  /// the gaps keep the spacing's height.
  virtual bool lanes() const = 0;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_IROUTER_HPP
