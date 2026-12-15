#ifndef DRIFTCORE_RULES_IPLACES_HPP
#define DRIFTCORE_RULES_IPLACES_HPP

#include <string>

#include "drift/core/finding/Location.hpp"

namespace drift {
namespace core {
namespace rules {

/// Where the tool read an entity, for the findings and breaches the rule engine tells (DS-1201 T4): the one home of a
/// place. The tool lends it to the engine beside Names, never to the facts, which keep a place relative to their roots
/// (DS-1155), so no machine path enters the facts or the delta. Asked once per finding and per kept breach.
class IPlaces {
 public:
  virtual ~IPlaces() = default;
  /// Where the entity of that identity was read.
  virtual drift::core::finding::Location of(const std::string& id) const = 0;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_IPLACES_HPP
