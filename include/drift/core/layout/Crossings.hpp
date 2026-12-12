#ifndef DRIFTCORE_LAYOUT_CROSSINGS_HPP
#define DRIFTCORE_LAYOUT_CROSSINGS_HPP

#include <cstddef>
#include <map>
#include <tuple>
#include <vector>

#include "drift/core/layout/Point.hpp"

namespace drift {
namespace core {
namespace layout {

/// The routes of one set as SecondJog::costly counts their crossings (DS-1101): every flat segment sorted by its y and
/// every upright one by its x, each with its edge, so an edge's crossings are found by search, not route by route. A
/// segment of no length or aslant crosses nothing, so it is left out.
class Crossings {
 public:
  explicit Crossings(const std::map<std::size_t, std::vector<Point>>& routes);

  /// How many times edge e's route crosses the others': a flat segment of one across an upright of the other,
  /// strictly inside both. 0 for an edge the set has no route of.
  int of(std::size_t e) const;

 private:
  // a segment: where it lies (a flat one's y, an upright one's x), the span it covers (from < to), and its edge
  std::vector<std::tuple<int, int, int, std::size_t>> flat_;     ///< every flat segment, by y
  std::vector<std::tuple<int, int, int, std::size_t>> upright_;  ///< every upright segment, by x
  std::map<std::size_t, std::vector<std::tuple<int, int, int, std::size_t>>> flatOf_;     ///< by edge, its flat segments
  std::map<std::size_t, std::vector<std::tuple<int, int, int, std::size_t>>> uprightOf_;  ///< by edge, its upright segments
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_CROSSINGS_HPP
