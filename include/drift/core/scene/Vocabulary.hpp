#ifndef DRIFTCORE_SCENE_VOCABULARY_HPP
#define DRIFTCORE_SCENE_VOCABULARY_HPP

#include <map>
#include <string>

#include "drift/core/scene/Link.hpp"
#include "drift/core/scene/Node.hpp"
#include "drift/core/scene/Role.hpp"
#include "drift/core/scene/SceneDocument.hpp"
#include "drift/core/scene/SceneKind.hpp"
#include "drift/core/scene/SceneTag.hpp"

namespace drift {
namespace core {
namespace scene {

/// The words a scene declares, read once (DS-1335): each node's role, each link's, and a row's label composed from its
/// parts with the notation of its kind, the text the tool measures and the scene writes. It names no word of any tool.
/// Built from a document whose declarations are broken (a word declared twice two ways, a notation naming a part the
/// core does not know, a node's tag whose word is not declared) it throws std::invalid_argument, naming it.
class Vocabulary {
 public:
  explicit Vocabulary(const SceneDocument& document);
  /// The node's own role, else its kind's, else its node kind's: a package and a module container, an interface
  /// contract, a unit type, a row member.
  Role role(const Node& node) const;
  /// A link's role, from its kind: inherits hierarchy, realises contract, owns ownership, shares, refs, uses and calls
  /// use; "" for a kind the core does not know.
  static std::string role(const Link& link);
  /// A row with parts as its kind's notation writes them, its shown tags after; any other node's label as its tool wrote it.
  std::string label(const Node& node) const;
  /// The word of a role (container, contract, type, value, function, member) and the role of a word; a word the core
  /// does not define throws std::invalid_argument, naming it.
  static std::string word(Role role);
  static Role named(const std::string& word);
  /// The core's notation, for a kind that declares none.
  static const std::string& coreNotation();

 private:
  static std::string compose(const std::string& notation, const Node& node);
  static void check(const std::string& notation);
  /// A group's text split around its one part's name; false when it holds no run of letters or more than one.
  static bool split(const std::string& text, std::string& out_before, std::string& out_part, std::string& out_after);
  static bool known(const std::string& part);
  /// What a part of a row says, into out_said; false when it says nothing (params says something when given, even empty).
  static bool value(const std::string& part, const Node& node, std::string& out_said);

  std::map<std::string, SceneKind> kinds_;
  std::map<std::string, SceneTag> tags_;
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_VOCABULARY_HPP
