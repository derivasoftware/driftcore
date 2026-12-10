#ifndef DRIFTCORE_DELTA_BETWEEN_HPP
#define DRIFTCORE_DELTA_BETWEEN_HPP

#include "drift/core/delta/ModelDelta.hpp"

namespace drift {
namespace core {
namespace delta {

/// What changed between two versions of a timeline (DS-1039), taken directly from the two, which it says.
struct Between {
  ModelDelta delta;
  bool direct = true;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_BETWEEN_HPP
