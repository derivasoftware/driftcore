#ifndef DRIFTCORE_FORMAT_FORMAT_HPP
#define DRIFTCORE_FORMAT_FORMAT_HPP

#include <map>
#include <string>
#include <vector>

#include "drift/core/emit/Sink.hpp"

namespace drift {
namespace core {
namespace format {

/// What a writer is given besides its document (DS-126): what the viewer's page is titled, styled, framed and embedded as.
struct FormatOptions {
  std::string title;                    ///< what a page or a frame is titled after
  std::string css = {};                 ///< a reader's stylesheet, applied after the viewer's
  std::vector<std::string> focus = {};  ///< the identities a page opens framed on
  bool embed = false;                   ///< the page as an iframe that carries it whole
  int height = 640;                     ///< the height of that frame, in pixels
  /// The diagrams a page's walkthroughs open, by name, each as render draws it in svg (DS-470); empty for a page
  /// with no walkthrough, which is written as it was.
  std::map<std::string, std::string> drawings = {};
  /// A timeline's box lives as JSON (delta::Lives::write, DS-1082): the page carries the global map beside the scene;
  /// empty for a page with none, which is written as it was.
  std::string lives = {};
  /// What changed, laid over the scene: a viewer::DeltaOverlay as JSON (DS-1081); empty for a page with no delta,
  /// which is written as it was.
  std::string delta = {};
  /// The page carries the Delta tab (DS-1153): a design's line, what each merge request changed, which it reads from
  /// the live session that serves it (GET /delta/index, /delta/step/<k>); false for a page without it, which is
  /// written as it was.
  bool line = false;
};

/// A writer of one kind of document that is no description yet (DS-126, DS-398): the viewer's page, which is the
/// scene in JSON inside its template (the drawings in svg and text are see-design's since DS-474, the IR a description
/// since DS-418). The writers of a document are found by name in the map FormatFactory makes; a writer never reads the
/// model. Whoever asks for the output lends the sink (DS-397): the page writes the scene into it.
template <typename D>
class IFormat {
 public:
  virtual ~IFormat() = default;
  /// The name the writer is found by in its factory's map: "html" for the viewer's page.
  virtual std::string name() const = 0;
  /// `document` written with `options` into the sink it is lent; what it returns is the sink's result.
  virtual std::string write(const D& document, const FormatOptions& options, emit::ISink& out_sink) const = 0;
};

/// What the writers share: it knows no description and no writer, and never reads the model.
namespace common {

/// Text deflated (zlib format) and written in base64: how the scene and the viewer travel inside a page, which a
/// browser inflates with its own DecompressionStream.
class Packing {
 public:
  /// `text` deflated and in base64.
  static std::string pack(const std::string& text);
  /// The text a pack holds; empty when it holds none.
  static std::string unpack(const std::string& packed);
};

}  // namespace common

}  // namespace format
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FORMAT_FORMAT_HPP
