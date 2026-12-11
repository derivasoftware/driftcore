#ifndef DRIFTCORE_SCENE_OUTCOME_HPP
#define DRIFTCORE_SCENE_OUTCOME_HPP

#include <string>

namespace drift {
namespace core {
namespace scene {

/// One way a use case may end: default when it goes well, a named scenario when it does not.
struct Outcome {
  std::string name;
  std::string returns;  ///< what it gives back when not what the use case returns
  std::string text;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_OUTCOME_HPP
