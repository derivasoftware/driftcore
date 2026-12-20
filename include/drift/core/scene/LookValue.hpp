#ifndef DRIFTCORE_SCENE_LOOKVALUE_HPP
#define DRIFTCORE_SCENE_LOOKVALUE_HPP

#include <string>

namespace drift {
namespace core {
namespace scene {

/// One property of a look resolved (DS-1336): its value and the rule that set it, by its index in the sheet; for a
/// value inherited by containment, the node it comes from.
struct LookValue {
  std::string property;
  std::string value;
  int rule = -1;       ///< the sheet's rule that set it
  int inherited = -1;  ///< the node it is inherited from, by its index; -1 when set on this one
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_LOOKVALUE_HPP
