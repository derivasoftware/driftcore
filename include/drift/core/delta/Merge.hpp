#ifndef DRIFTCORE_DELTA_MERGE_HPP
#define DRIFTCORE_DELTA_MERGE_HPP

#include <string>
#include <string_view>
#include <vector>

#include "drift/core/delta/Pair.hpp"
#include "drift/core/delta/Rule.hpp"

namespace drift {
namespace core {
namespace delta {

/// Several entities of the version before become one of the version after (REQ-01496-1): members of two or more owners
/// moved up to an owner they all derive from. The keys before are sorted; the side after holds one key, the shape
/// left open for one entity becoming several. With the rule, the evidence in words, and whether a person confirms it.
struct Merge {
  std::vector<std::string> before;
  std::vector<std::string> after;
  Rule rule = Rule::Lifted;
  std::string evidence;
  bool proposed = false;
  std::string_view ruleName() const noexcept { return Pair::nameOf(rule); }
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_MERGE_HPP
