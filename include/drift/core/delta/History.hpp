#ifndef DRIFTCORE_DELTA_HISTORY_HPP
#define DRIFTCORE_DELTA_HISTORY_HPP

#include <string>
#include <vector>

#include "drift/core/delta/HistoryEvent.hpp"

namespace drift {
namespace core {
namespace delta {

/// A key's history along a timeline (DS-1039), the steps that touched it in order, back to the first key the ladder
/// paired it from and on under every key it paired it to; composed along the steps, which it says, as the delta
/// between two versions says it was taken directly.
struct History {
  std::string key;
  bool composed = true;
  std::vector<HistoryEvent> events;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_HISTORY_HPP
