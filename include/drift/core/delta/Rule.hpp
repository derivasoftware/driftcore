#ifndef DRIFTCORE_DELTA_RULE_HPP
#define DRIFTCORE_DELTA_RULE_HPP

#include <cstdint>

namespace drift {
namespace core {
namespace delta {

/// The rule of the ladder that paired an entity of one version with one of the next (REQ-01470-1). Key is the first
/// level (identity); Aligned, Content, Carried and Neighbours the second (anchors and propagation); Lineage the third.
enum class Rule : std::uint8_t { Key, Aligned, Content, Carried, Neighbours, Lineage };

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_RULE_HPP
