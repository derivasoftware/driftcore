#ifndef DRIFTCORE_SCENE_IIDENTITIES_HPP
#define DRIFTCORE_SCENE_IIDENTITIES_HPP

#include <string>

namespace drift {
namespace core {
namespace scene {

/// How a tool spells a behaviour's identity (DS-1071): the scene names a link's sequences and a walkthrough step's
/// behaviour by the tool's own identities, and only the tool knows where in such a text the subject ends and the
/// scenario begins. The scene asks; ds answers with its model's identities.
class IIdentities {
 public:
  virtual ~IIdentities() = default;
  /// The identity a behaviour is written for: X for X::sequence or X::sequence/scenario; "" when the text names no
  /// behaviour.
  virtual std::string subject(const std::string& identity) const = 0;
  /// The scenario a behaviour walks: s for X::sequence/s; "" for the default path or no behaviour.
  virtual std::string scenario(const std::string& identity) const = 0;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_IIDENTITIES_HPP
