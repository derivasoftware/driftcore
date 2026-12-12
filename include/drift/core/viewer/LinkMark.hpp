#ifndef DRIFTCORE_VIEWER_LINKMARK_HPP
#define DRIFTCORE_VIEWER_LINKMARK_HPP

#include <string>

namespace drift {
namespace core {
namespace viewer {

/// A relation a change added or removed, as the viewer marks it (DS-1081): its two ends, its kind and the mark.
struct LinkMark {
  std::string from;
  std::string kind;
  std::string to;
  std::string mark;
};

}  // namespace viewer
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_VIEWER_LINKMARK_HPP
