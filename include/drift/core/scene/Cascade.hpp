#ifndef DRIFTCORE_SCENE_CASCADE_HPP
#define DRIFTCORE_SCENE_CASCADE_HPP

#include <string>
#include <vector>

#include "drift/core/scene/Looks.hpp"
#include "drift/core/scene/SceneDocument.hpp"
#include "drift/core/scene/StyleRule.hpp"
#include "drift/core/scene/StyleSheet.hpp"

namespace drift {
namespace core {
namespace scene {

/// Resolves each node's and each relation's look from a sheet (DS-1336): every property a rule that holds for it sets,
/// the later rule winning, the rules ordered by layer first, then by specificity, then as written. text and dim are
/// inherited by containment, and so is hidden, which nothing inside a hidden node undoes. It keeps the document and
/// the sheet by reference; a parent or a relation's end names the last node of its identity, as the placer reads it.
class Cascade {
 public:
  /// `roles` gives each node's role word, in the document's order; a relation's role is the core's, from its kind.
  Cascade(const SceneDocument& document, const StyleSheet& sheet, const std::vector<std::string>& roles);
  /// The looks of every node and relation, and the rules that hold for nothing.
  Looks resolve() const;
  /// Whether a node's rule holds for the node of that index, and a relation's rule for the relation of that index.
  bool holds(const StyleRule& rule, int node) const;
  bool holdsForLink(const StyleRule& rule, int link) const;
  /// The role word of a node kind, for a scene that says none: package and module container, interface contract, row
  /// member, the rest type.
  static std::string roleOfKind(const std::string& kind);
  /// The role word of a relation kind: inherits hierarchy, realises contract, owns ownership, shares, refs, uses and
  /// calls use; "" for a kind the core gives no role.
  static std::string roleOfLink(const std::string& kind);

 private:
  bool within(int node, const std::string& id) const;
  bool clause(const StyleClause& c, int node) const;
  bool linkClause(const StyleClause& c, int link) const;

  const SceneDocument& document_;
  const StyleSheet& sheet_;
  std::vector<std::string> roles_;
  std::vector<int> parent_;           ///< by node: its parent's index, -1 at the top
  std::vector<int> from_;  ///< by relation: its from end's index, -1 when not drawn
  std::vector<int> to_;    ///< by relation: its to end's index, -1 when not drawn
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_CASCADE_HPP
