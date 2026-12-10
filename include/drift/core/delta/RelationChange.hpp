#ifndef DRIFTCORE_DELTA_RELATIONCHANGE_HPP
#define DRIFTCORE_DELTA_RELATIONCHANGE_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace drift {
namespace core {
namespace delta {

/// A relation added or removed between two versions (DS-1036), as written: its kind, its two ends, what qualifies the
/// pair, whether the tool derives it from other facts, and how many more (or fewer) of it the later version holds.
struct RelationChange {
  std::string kind;
  std::string from;
  std::string to;
  std::string qualifier;
  bool derived = false;
  std::uint32_t count = 1;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_RELATIONCHANGE_HPP
