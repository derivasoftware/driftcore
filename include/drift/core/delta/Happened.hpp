#ifndef DRIFTCORE_DELTA_HAPPENED_HPP
#define DRIFTCORE_DELTA_HAPPENED_HPP

#include <cstdint>

namespace drift {
namespace core {
namespace delta {

/// What a step of a timeline did to a key (DS-1039).
enum class Happened : std::uint8_t {
  Added,    ///< the key is written where the version before held none
  Changed,  ///< its kind, parent or a field of every class but cosmetic
  Moved,    ///< only where it is written
  Removed,  ///< the version holds the key no more
  Matched,  ///< the ladder paired it with another key of the next version, under which its history goes on
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_HAPPENED_HPP
