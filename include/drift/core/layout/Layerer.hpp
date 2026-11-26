#ifndef DRIFTCORE_LAYOUT_LAYERER_HPP
#define DRIFTCORE_LAYOUT_LAYERER_HPP

#include <vector>

#include "drift/core/layout/Component.hpp"
#include "drift/core/layout/Layering.hpp"
#include "drift/core/layout/Rect.hpp"
#include "drift/core/layout/Spacing.hpp"

namespace drift {
namespace core {
namespace layout {

/// Assigns the layers of one component (DS-370, DS-392): a cycle is broken by reversing the edge that closes it in
/// a walk over the written order, every node goes as low as its longest path from the sources, and a long edge gets a
/// dummy in every layer it crosses, so it is ordered and placed like a node.
class Layerer {
 public:
  explicit Layerer(const Spacing& spacing);
  /// The component layered, its nodes sized as `rel` holds them.
  Layering of(const Component& c, const std::vector<Rect>& rel) const;

 private:
  Spacing spacing_;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_LAYERER_HPP
