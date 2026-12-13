#ifndef DRIFTCORE_VIEWER_VIEWERPAGE_HPP
#define DRIFTCORE_VIEWER_VIEWERPAGE_HPP

#include <map>
#include <string>
#include <vector>

#include "drift/core/emit/Sink.hpp"
#include "drift/core/format/Format.hpp"
#include "drift/core/scene/IIdentities.hpp"
#include "drift/core/scene/SceneDocument.hpp"

namespace drift {
namespace core {
namespace viewer {

/// The viewer as one self-contained page with the scene inside, or that page as an iframe when options.embed
/// asks (ds render -f html), moved from ds by DS-1071. It is no technology (DS-398): it is the scene in JSON inside
/// its template (Assets::page). The scene is described into the sink the page is lent, which is compact, and so are
/// the identities it opens framed on, one after the other. The tool lends the identities its scene is named by.
class ViewerPage : public drift::core::format::IFormat<drift::core::scene::SceneDocument> {
 public:
  explicit ViewerPage(const drift::core::scene::IIdentities& identities);
  std::string name() const override;
  std::string write(const drift::core::scene::SceneDocument& document, const drift::core::format::FormatOptions& options,
                    drift::core::emit::ISink& out_sink) const override;

 private:
  /// The viewer as one self-contained page with the scene inside, titled after the workspace.
  std::string page(const drift::core::scene::SceneDocument& document, const std::string& title, const std::string& css,
                   const std::vector<std::string>& focus, const std::map<std::string, std::string>& drawings,
                   const std::string& lives, const std::string& delta, bool line, drift::core::emit::ISink& out_sink) const;
  /// A page as an iframe that carries it whole (srcdoc), to paste into any HTML document.
  static std::string frame(const std::string& page, const std::string& title, int height);

  const drift::core::scene::IIdentities& identities_;
};

}  // namespace viewer
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_VIEWER_VIEWERPAGE_HPP
