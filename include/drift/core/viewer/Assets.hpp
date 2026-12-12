#ifndef DRIFTCORE_VIEWER_ASSETS_HPP
#define DRIFTCORE_VIEWER_ASSETS_HPP

#include <string>

namespace drift {
namespace core {
namespace viewer {

/// The viewer's files, compiled into driftcore by CMake from viewer/ (DS-1071; ds carried them before): one binary
/// and its wasm build both write a page with nothing beside them. A tool that serves them as files reads the same
/// ones from DRIFTCORE_VIEWER_DIR.
class Assets {
 public:
  /// viewer/scene.html: the page, with the places the scene fills (/*SCENE*/, /*TITLE*/, /*CSS*/, /*FOCUS*/).
  static const std::string& page();
  /// viewer/walkplayer.js then viewer/walk.js: the walkthroughs' mode, put into a page only when its scene has a
  /// walkthrough (DS-470).
  static const std::string& walk();
  /// viewer/drawings.js: a drawing at rest and lit (DS-491), carried beside the walkthroughs' mode.
  static const std::string& drawings();
  /// viewer/delta.js: what changed, laid over the scene (DS-1081), put into a page only when it is given a delta.
  static const std::string& delta();
};

}  // namespace viewer
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_VIEWER_ASSETS_HPP
