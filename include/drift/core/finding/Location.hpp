#ifndef DRIFTCORE_FINDING_LOCATION_HPP
#define DRIFTCORE_FINDING_LOCATION_HPP

#include <string>

namespace drift {
namespace core {
namespace finding {

/// Where something was read from: the file, where it starts and where it ends, 1-based (DriftSpec's model::Location).
struct Location {
  std::string file;
  int line = 0;
  int column = 0;
  int endLine = 0;  ///< the place right after its last character; 0 when not known (DS-172)
  int endColumn = 0;
};

}  // namespace finding
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FINDING_LOCATION_HPP
