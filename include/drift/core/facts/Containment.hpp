#ifndef DRIFTCORE_FACTS_CONTAINMENT_HPP
#define DRIFTCORE_FACTS_CONTAINMENT_HPP

#include <cstdint>

namespace drift {
namespace core {
namespace facts {

/// The shape of an entity's children (DS-1035): found by their keys, or kept in the order written, as a sequence's
/// messages are, where a key is only a place.
enum class Containment : std::uint8_t {
  Keyed,
  Ordered,
};

}  // namespace facts
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FACTS_CONTAINMENT_HPP
