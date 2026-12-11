#ifndef DRIFTCORE_SCENE_CALL_HPP
#define DRIFTCORE_SCENE_CALL_HPP

#include <string>

namespace drift {
namespace core {
namespace scene {

/// One call of a behaviour, as written: whom it calls and which behaviour it goes on into.
struct Call {
  std::string to;      ///< the node it calls
  std::string label;   ///< the call as written, op(args)
  int expands = -1;    ///< the behaviour of the callee it goes on into, or -1
  std::string result;  ///< what comes back, when the sequence names it
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_CALL_HPP
