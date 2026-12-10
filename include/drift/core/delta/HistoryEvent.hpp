#ifndef DRIFTCORE_DELTA_HISTORYEVENT_HPP
#define DRIFTCORE_DELTA_HISTORYEVENT_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "drift/core/delta/Happened.hpp"

namespace drift {
namespace core {
namespace delta {

/// A step of a key's history (DS-1039): the step, its revision, what it did, and for a change the content fields
/// whose text changed, appeared or went, with "kind" and "parent" when those changed, in byte order.
struct HistoryEvent {
  std::uint32_t step = 0;
  std::string revision;
  Happened happened = Happened::Added;
  std::vector<std::string> fields;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_HISTORYEVENT_HPP
