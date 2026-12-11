#ifndef DRIFTCORE_DELTA_FINDINGCHANGE_HPP
#define DRIFTCORE_DELTA_FINDINGCHANGE_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace drift {
namespace core {
namespace delta {

/// A finding added, removed or changed between two versions (DS-1036), without its place: its code, severity, subject,
/// message and the keys it binds, and how many more (or fewer) of it the later version holds. A finding is what its
/// code, subject and bound keys are (REQ-01481-1, DS-1040); a changed one says the same of them in other words or at
/// another severity, and keeps what it said before. Each has its cause (REQ-01480-2): "facts", with the keys of the
/// fact delta among its subject and bound keys; "engine", when the two frames name another tool or engine version;
/// "both"; or "unexplained".
struct FindingChange {
  std::string code;
  std::string severity;
  std::string subject;
  std::string message;
  std::vector<std::string> bound;
  std::uint32_t count = 1;
  std::string wasSeverity;  ///< a changed finding's severity before; "" otherwise
  std::string wasMessage;   ///< a changed finding's message before; "" otherwise
  std::string cause;
  std::vector<std::string> keys;  ///< its subject and bound keys in the fact delta, sorted
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_FINDINGCHANGE_HPP
