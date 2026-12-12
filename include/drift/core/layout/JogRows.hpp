#ifndef DRIFTCORE_LAYOUT_JOGROWS_HPP
#define DRIFTCORE_LAYOUT_JOGROWS_HPP

#include <utility>
#include <vector>

#include "drift/core/layout/JogRun.hpp"

namespace drift {
namespace core {
namespace layout {

/// The rows the horizontal jogs of one gap take (DS-352, REQ-01500-1): jogs that do not overlap share a row. Each jog
/// is a span [left, right] of x; two share a row when the later starts at least `air` past the end of the earlier.
/// Two ways, as the spacing says (JogPacking): directed() keeps the order in which legs do not cross, the default;
/// pack() takes the fewest rows. The positioner sizes a gap with one over spans as wide as the router may draw them;
/// the router places its jogs with the same one, over the spans it draws.
class JogRows {
 public:
  /// The row of each span, 0 the first, by left-edge packing: the spans taken by their left end (ties by their right),
  /// each on the first row whose last span ends `air` before it starts, else on a new row. The fewest rows the spans
  /// can take: as many as meet at one column, the air counted.
  static std::vector<int> pack(const std::vector<std::pair<int, int>>& spans, int air);
  /// The row of each run, in two blocks: those heading left (or straight down) above, those heading right below. In
  /// each, a run goes higher than one it overlaps that starts after it, heading left (the one starting further right,
  /// heading right), which is the order in which their legs do not cross; it shares a row only below every run it
  /// overlaps that must be above it, else it takes a new row at the bottom of its block.
  static std::vector<int> directed(const std::vector<JogRun>& runs, int air);
  /// How many rows directed() gives the runs: 0 for none.
  static int countDirected(const std::vector<JogRun>& runs, int air);
  /// How many rows pack() gives the spans: 0 for none.
  static int count(const std::vector<std::pair<int, int>>& spans, int air);
  /// The air two jogs on one row keep between them: a lane, and at least the two columns a blank character needs.
  static int air(int lane) { return lane < 2 ? 2 : lane; }
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_JOGROWS_HPP
