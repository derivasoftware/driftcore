#ifndef DRIFTCORE_DELTA_NEIGHBOUR_HPP
#define DRIFTCORE_DELTA_NEIGHBOUR_HPP

#include <cstdint>
#include <string_view>
#include <tuple>

namespace drift {
namespace core {
namespace delta {

/// One neighbour of an entity in its version: through which relation kind (its name; "contains" for the parent and
/// the children), which way ('>' from the entity, '<' to it) and which entity of the same version.
struct Neighbour {
  std::string_view relation;
  char direction = '>';
  std::uint32_t other = 0;

  bool operator<(const Neighbour& o) const noexcept {
    return std::tie(relation, direction, other) < std::tie(o.relation, o.direction, o.other);
  }
  bool operator==(const Neighbour& o) const noexcept {
    return relation == o.relation && direction == o.direction && other == o.other;
  }
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_NEIGHBOUR_HPP
