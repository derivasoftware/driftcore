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
  /// viewer/globalmap.js: the global map (DS-1082), put into a page only with a timeline's box lives beside the scene.
  static const std::string& globalmap();
  /// viewer/film.js: the replay (DS-1082), put into a page with the global map; it draws through the delta's mode.
  static const std::string& film();
  /// viewer/delta.js: what changed, laid over the scene (DS-1081), put into a page only when it is given a delta.
  static const std::string& delta();
  /// viewer/deltatab.js: the Delta tab (DS-1153), a design's line read from the live session, put into a page only
  /// when it is asked to carry it, after the delta's mode, which it draws through.
  static const std::string& deltatab();
  /// viewer/core.style: the core's layer (DS-1337), the rules every scene resolves first, by role, by the core's node
  /// kinds and by its relation kinds.
  static const std::string& coreStyle();
  /// viewer/placer.wasm, as its bytes: the core's placer built for the browser (DS-1349), for the viewer to place the
  /// scene again when a size rule changes; unpacked from placerPack() at its first use.
  static const std::string& placer();
  /// viewer/placer.pack: placer.wasm's bytes packed as a page carries them, compiled in packed (DS-1351), so a page
  /// copies it and packs nothing; every page but one of several workspaces set apart carries it as PLACER.
  static const std::string& placerPack();
  /// The viewer's code as a page carries it, taken from page(): its script, without the scene and the identities it
  /// opens framed on, which change from one page to another; the title's place (/*TITLE*/) is kept, for the page to
  /// fill when it opens (DS-1357), and the lines that are only a comment are left out.
  static const std::string& viewerCode();
  /// The viewer's own styles as a page carries them, taken from page(): its first stylesheet, ahead of the theme's.
  static const std::string& viewerStyle();
  /// viewer/viewer.pack: viewerCode() packed as a page carries it, compiled in packed (DS-1357), so a page with no
  /// mode of its own copies it and packs nothing; DRIFTCORE_WRITE_FIXTURES=1 writes it anew from viewer/.
  static const std::string& viewerPack();
  /// viewer/style.pack: viewerStyle() packed as a page carries it, compiled in packed (DS-1357): every page copies it.
  static const std::string& stylePack();
};

}  // namespace viewer
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_VIEWER_ASSETS_HPP
