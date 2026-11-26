#ifndef DRIFTCORE_LAYOUT_ROUTERFACTORY_HPP
#define DRIFTCORE_LAYOUT_ROUTERFACTORY_HPP

#include <memory>
#include <string>

#include "drift/core/layout/IRouter.hpp"
#include "drift/core/layout/Spacing.hpp"

namespace drift {
namespace core {
namespace layout {

/// The one place that names the routers of the layered engine (DS-392).
class RouterFactory {
 public:
  /// The router that runs edges orthogonally through the layers' lanes.
  static std::unique_ptr<IRouter> orthogonal(const Spacing& spacing);
  /// The router that runs edges as smooth curves through the layering's waypoints, a box's relation with itself a loop
  /// beside it, each label on its curve clear of the boxes (DS-443): a state diagram's.
  static std::unique_ptr<IRouter> curved(const Spacing& spacing);
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_ROUTERFACTORY_HPP
