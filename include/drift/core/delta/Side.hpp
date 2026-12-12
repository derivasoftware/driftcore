#ifndef DRIFTCORE_DELTA_SIDE_HPP
#define DRIFTCORE_DELTA_SIDE_HPP

namespace drift {
namespace core {
namespace delta {

/// Which of the two versions a ladder matches a key belongs to (DS-1089, REQ-01474-1): one key may be in both, and a
/// tool may name it differently in each, a step keyed by its place most of all.
enum class Side { Before, After };

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_SIDE_HPP
