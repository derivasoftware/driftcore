#ifndef DRIFTCORE_SCENE_STYLEPROBLEM_HPP
#define DRIFTCORE_SCENE_STYLEPROBLEM_HPP

#include <string>

namespace drift {
namespace core {
namespace scene {

/// A rule the sheet could not read, left out, or a rule that matches nothing (DS-1336), with where it is written.
struct StyleProblem {
  std::string file;
  int line = 0;
  std::string message;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_STYLEPROBLEM_HPP
