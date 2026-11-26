#ifndef DRIFTCORE_LAYOUT_IENGINE_HPP
#define DRIFTCORE_LAYOUT_IENGINE_HPP

#include "drift/core/layout/Graph.hpp"
#include "drift/core/layout/Placement.hpp"

namespace drift {
namespace core {
namespace layout {

/// A layout engine (DS-392): nested sized boxes and the edges between them in, where they land and how the edges run
/// out. It knows nothing of what the boxes stand for.
class IEngine {
 public:
  virtual ~IEngine() = default;
  /// Where the boxes of `graph` land and how its edges run.
  virtual Placement place(const Graph& graph) const = 0;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_IENGINE_HPP
