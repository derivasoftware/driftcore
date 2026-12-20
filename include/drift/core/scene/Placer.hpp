#ifndef DRIFTCORE_SCENE_PLACER_HPP
#define DRIFTCORE_SCENE_PLACER_HPP

#include <map>
#include <set>
#include <string>
#include <vector>

#include "drift/core/layout/Frame.hpp"
#include "drift/core/scene/Looks.hpp"
#include "drift/core/scene/PlacedScene.hpp"
#include "drift/core/scene/PlacementProfile.hpp"
#include "drift/core/scene/ResolvedSizes.hpp"
#include "drift/core/scene/SceneDocument.hpp"
#include "drift/core/scene/SizeRule.hpp"

namespace drift {
namespace core {
namespace scene {

/// Places a scene from each node's parent, the order the tool gives its children, their measures and the tool's
/// profile, after the size rules (DS-1334), through the packing engine. One call serves a static page and a restyle,
/// and the same source compiles to WebAssembly for the browser (DS-1349). A parent or link names the last node of its
/// identity; a node whose parent is missing or whose parents come back to it sits at the top, a row there undrawn.
/// It places through the packing engine alone, so the browser's build links no other engine. It keeps the document it
/// is given by reference: the document outlives it.
class Placer {
 public:
  /// Reads the tree and the inheritance of `document` as `profile` says; the document's boxes are not read.
  Placer(const SceneDocument& document, const PlacementProfile& profile);
  /// Places every node after `rules`, a later rule winning; with `follow`, no container's shelves come out wider than
  /// the widths it names, as an earlier placement kept them (PlacedScene::widths). With `isolated` not empty, only the
  /// nodes of those identities are placed, each with what is inside it, at the top, together: the boxes around them
  /// are not drawn and take no room (DS-1349); an identity no node has is ignored, and a row stands for its unit.
  PlacedScene place(const std::vector<SizeRule>& rules, const std::map<std::string, double>* follow = nullptr,
                    const std::set<std::string>* isolated = nullptr) const;
  /// What `rules` make of each node, a later rule winning: whether it is hidden and how it is laid out. A container
  /// collapsed hides everything inside it; a unit collapsed, or in a container laid out as a list, hides its rows.
  ResolvedSizes resolve(const std::vector<SizeRule>& rules) const;
  /// Places every node as `sizes` says, folded already (resolve, sizes), following and isolating as place does.
  PlacedScene placeAs(const ResolvedSizes& sizes, const std::map<std::string, double>* follow = nullptr,
                    const std::set<std::string>* isolated = nullptr) const;
  /// What the resolved looks make of each node (DS-1336): hidden and layout, whichever layer set them, a layout a box
  /// cannot take left as it is, an inherited layout not taken; with `hidePrivate`, a private row hidden too. Folded
  /// as resolve folds.
  ResolvedSizes sizes(const Looks& looks, bool hidePrivate = false) const;

 private:
  bool matches(int node, const std::string& selector) const;
  void fold(ResolvedSizes& r) const;
  bool container(int node) const;
  drift::core::layout::Frame build(int node, const ResolvedSizes& r) const;
  drift::core::layout::Frame leaf(int node, const ResolvedSizes& r) const;
  std::vector<drift::core::layout::Frame> blocks(std::vector<drift::core::layout::Frame> units) const;
  void inheritOrder(std::vector<drift::core::layout::Frame>& boxes) const;
  drift::core::layout::Frame shelves(const std::string& id, const ContainerMeasures& c) const;
  static std::string key(int node);
  static int nodeOf(const std::string& key);

  const SceneDocument& document_;
  PlacementProfile profile_;
  std::vector<int> parent_;                  ///< by node: its parent's index, -1 at the top
  std::vector<std::vector<int>> kids_;       ///< by node: its children, in the order the tool gives them
  std::vector<std::vector<int>> bases_;      ///< by node: the nodes it inherits from
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_PLACER_HPP
