#ifndef DRIFTCORE_FACTS_FRAME_HPP
#define DRIFTCORE_FACTS_FRAME_HPP

#include <string>
#include <vector>

namespace drift {
namespace core {
namespace facts {

/// What a version was read in (DS-1035): the tool and engine that read it, the revision of their language, and the
/// roots read. A finding that comes or goes with the frame and not with the facts is the engine's, not the design's.
struct Frame {
  std::string tool;
  std::string engine;
  std::string revision;
  std::vector<std::string> roots;
};

}  // namespace facts
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FACTS_FRAME_HPP
