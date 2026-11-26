#ifndef DRIFTCORE_RENDER_LANE_HPP
#define DRIFTCORE_RENDER_LANE_HPP

#include "drift/core/render/Ir.hpp"

namespace drift {
namespace core {
namespace render {

/// A lifeline of a sequence drawn in SVG (DS-371): its node, the x of its centre and the width of its head.
struct Lane {
  const IrNode* node;
  int cx = 0;
  int headW = 0;
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_LANE_HPP
