#ifndef DRIFTCORE_DELTA_PAIR_HPP
#define DRIFTCORE_DELTA_PAIR_HPP

#include <cstdint>
#include <string>
#include <string_view>

#include "drift/core/delta/Rule.hpp"

namespace drift {
namespace core {
namespace delta {

/// One entity of the version before paired with one of the version after, with what paired them (REQ-01470-1): the
/// level (1 identity, 2 anchors and propagation, 3 lineage), the rule, the evidence in words, and whether the evidence
/// is thin enough that a person confirms the pair before it is taken (Owner, 2026-12-11, decision 8).
struct Pair {
  std::string before;
  std::string after;
  std::uint8_t level = 1;
  Rule rule = Rule::Key;
  std::string evidence;
  bool proposed = false;

  std::string_view ruleName() const noexcept;  ///< key, aligned, content, carried, neighbours, lineage or lifted
  static std::string_view nameOf(Rule rule) noexcept;  ///< a rule's word, for a pair or a merge
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_PAIR_HPP
