#ifndef DRIFTCORE_DELTA_TICK_HPP
#define DRIFTCORE_DELTA_TICK_HPP

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace drift {
namespace core {
namespace delta {

/// One version as a viewer names it (DS-1081): its revision, the title, author and date of the change that made it,
/// and what that change did, counted by mark (added, changed, ...) and by perspective, each in byte order of its word;
/// breaking when the tool says the change breaks what reads it. The before and after of an overlay, and one tick of a
/// timeline's strip.
struct Tick {
  std::string revision;
  std::string title;
  std::string author;
  std::string date;
  std::vector<std::pair<std::string, std::uint32_t>> counts;
  std::vector<std::pair<std::string, std::uint32_t>> perspectives;
  bool breaking = false;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_TICK_HPP
