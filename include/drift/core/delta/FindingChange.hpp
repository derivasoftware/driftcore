#ifndef DRIFTCORE_DELTA_FINDINGCHANGE_HPP
#define DRIFTCORE_DELTA_FINDINGCHANGE_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace drift {
namespace core {
namespace delta {

/// A finding added or removed between two versions (DS-1036), without its place: its code, severity, subject, message
/// and the keys it binds, and how many more (or fewer) of it the later version holds.
struct FindingChange {
  std::string code;
  std::string severity;
  std::string subject;
  std::string message;
  std::vector<std::string> bound;
  std::uint32_t count = 1;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_FINDINGCHANGE_HPP
