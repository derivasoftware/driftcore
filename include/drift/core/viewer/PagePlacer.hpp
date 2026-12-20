#ifndef DRIFTCORE_VIEWER_PAGEPLACER_HPP
#define DRIFTCORE_VIEWER_PAGEPLACER_HPP

#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "drift/core/scene/PlacementProfile.hpp"
#include "drift/core/scene/Placer.hpp"
#include "drift/core/scene/SceneDocument.hpp"

namespace drift {
namespace core {
namespace viewer {

/// The viewer's page placing its scene again (DS-1349): it reads the scene as SceneDescription writes it into the page
/// (each node's parent, kind, visibility and measures, the links and the placement profile) and places it with
/// scene::Placer after the size rules and the isolation the viewer asks for, following the page's own placement so the
/// page does not jump. It is what placer.wasm runs in the browser, and it throws nothing: a broken scene leaves it not
/// ready and a broken ask is refused, each with its error, so the build for the browser needs no exceptions.
class PagePlacer {
 public:
  /// Reads `scene`, the JSON the page carries; ready() says whether it could be placed: it needs nodes and a placement.
  explicit PagePlacer(std::string_view scene);
  PagePlacer(const PagePlacer& other) = delete;  // its placer refers to its own document
  PagePlacer& operator=(const PagePlacer& other) = delete;
  /// Whether the scene was read and carries a placement.
  bool ready() const;
  /// What went wrong with the last scene or ask; empty when nothing did.
  const std::string& error() const;
  /// How many nodes the scene has, in the order it writes them.
  int nodes() const;
  /// Places the scene as `ask`, a JSON object, says: "rules", the size rules as [selector, property, value] in order, a
  /// later one winning; "isolated", the identities to place alone, together at the top; "follow", false to let the
  /// shelves come out wider than the page's placement made them (true when absent). False, with the error and the
  /// last result kept, when the ask is broken or the scene is not ready.
  bool place(std::string_view ask);
  /// The last placement: the world (x, y, w, h), then for each node in the scene's order whether it is shown (1 or 0)
  /// and its box (x, y, w, h).
  const std::vector<double>& result() const;

 private:
  bool read(std::string_view scene);

  drift::core::scene::SceneDocument document_;
  std::unique_ptr<drift::core::scene::Placer> placer_;
  std::map<std::string, double> widths_;  ///< the shelves' widths of the page's placement, every member drawn: followed
  std::vector<double> result_;
  std::string error_;
};

}  // namespace viewer
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_VIEWER_PAGEPLACER_HPP
