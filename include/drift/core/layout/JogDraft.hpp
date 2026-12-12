#ifndef DRIFTCORE_LAYOUT_JOGDRAFT_HPP
#define DRIFTCORE_LAYOUT_JOGDRAFT_HPP

#include <cstddef>

namespace drift {
namespace core {
namespace layout {

/// A jog of an edge's draft, its row not yet set (DS-1101): the edge, which point of its polyline the jog starts at,
/// from and to which x, and the band [bandTop, bandBottom] of the gap it turns in.
struct JogDraft {
  std::size_t edge = 0;
  std::size_t index = 0;
  int fromX = 0;
  int toX = 0;
  int bandTop = 0;
  int bandBottom = 0;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_JOGDRAFT_HPP
