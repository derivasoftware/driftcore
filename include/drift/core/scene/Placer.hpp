#ifndef DRIFTCORE_SCENE_PLACER_HPP
#define DRIFTCORE_SCENE_PLACER_HPP

#include <map>
#include <string>
#include <vector>

#include "drift/core/layout/Frame.hpp"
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
/// It keeps the document it is given by reference: the document outlives it.
class Placer {
 public:
  /// Reads the tree and the inheritance of `document` as `profile` says; the document's boxes are not read.
  Placer(const SceneDocument& document, const PlacementProfile& profile);
  /// Places every node after `rules`, a later rule winning; with `follow`, no container's shelves come out wider than
  /// the widths it names, as an earlier placement kept them (PlacedScene::widths).
  PlacedScene place(const std::vector<SizeRule>& rules, const std::map<std::string, double>* follow = nullptr) const;
  /// What `rules` make of each node, a later rule winning: whether it is hidden and how it is laid out. A container
  /// collapsed hides everything inside it; a unit collapsed, or in a container laid out as a list, hides its rows.
  ResolvedSizes resolve(const std::vector<SizeRule>& rules) const;

 private:
  bool matches(int node, const std::string& selector) const;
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
