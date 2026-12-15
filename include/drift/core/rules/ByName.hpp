#ifndef DRIFTCORE_RULES_BYNAME_HPP
#define DRIFTCORE_RULES_BYNAME_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace drift {
namespace core {
namespace rules {

/// Each name's tuples at one position of a definition, by the order they came in, and how many tuples are in it
/// (REQ-01661-1).
struct ByName {
  std::unordered_map<const std::string*, std::vector<std::uint32_t>> rows;
  std::size_t done = 0;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_BYNAME_HPP
