#ifndef DRIFTCORE_LAYOUT_ORDERER_HPP
#define DRIFTCORE_LAYOUT_ORDERER_HPP

#include "drift/core/layout/Layering.hpp"

namespace drift {
namespace core {
namespace layout {

/// Orders each layer to cross less (DS-370, DS-392): barycentre sweeps down and up, four times, stable so the written
/// order breaks ties.
class Orderer {
 public:
  /// Reorders the rows of `layering`.
  static void order(Layering& layering);
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_ORDERER_HPP
