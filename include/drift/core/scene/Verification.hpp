#ifndef DRIFTCORE_SCENE_VERIFICATION_HPP
#define DRIFTCORE_SCENE_VERIFICATION_HPP

#include <string>
#include <vector>

namespace drift {
namespace core {
namespace scene {

/// A verification and what it proves: the requirements and constraints, the method, the tests.
struct Verification {
  std::string id;
  std::string title;
  std::string status;
  std::string method;  ///< test, review, analysis or inspection
  std::vector<std::string> tests;
  std::vector<std::string> requirements;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_VERIFICATION_HPP
