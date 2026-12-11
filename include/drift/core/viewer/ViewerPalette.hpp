#ifndef DRIFTCORE_VIEWER_VIEWERPALETTE_HPP
#define DRIFTCORE_VIEWER_VIEWERPALETTE_HPP

#include <map>
#include <string>
#include <vector>

#include "drift/core/theme/Palette.hpp"
#include "drift/core/theme/Token.hpp"

namespace drift {
namespace core {
namespace viewer {

/// The colours of the viewer's pages (DS-1095): the viewer (scene.html), its night theme (themes/night.css) and the
/// live session's page (python/drift_core/live/live_page.py). The core owns them since the viewer lives in the core:
/// each page's tokens, light and dark, and its stylesheet, where each value goes. A tool that draws with pages of its
/// own adds them to these (a tool's playground may take its colours from the viewer's, by role).
class ViewerPalette {
 public:
  /// Each page's tokens, light and dark, by the page's name: viewer, viewer-night, live.
  static std::map<std::string, std::vector<drift::core::theme::Token>> pages();
  /// Each page's stylesheet before its values are put in, by the page's name, written as theme::Palette reads it.
  static std::map<std::string, std::string> styleSheets();
  /// The palette the pages' regions are written from: the plain palette's drawing and these pages.
  static drift::core::theme::Palette palette();

 private:
  static const char* const kViewer;       ///< viewer/scene.html: where each value of the page goes
  static const char* const kViewerNight;  ///< viewer/themes/night.css: where each value of the page goes
  static const char* const kLivePage;     ///< python/drift_core/live/live_page.py: where each value of the page goes
};

}  // namespace viewer
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_VIEWER_VIEWERPALETTE_HPP
