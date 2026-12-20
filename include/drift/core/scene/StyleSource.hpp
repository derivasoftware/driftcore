#ifndef DRIFTCORE_SCENE_STYLESOURCE_HPP
#define DRIFTCORE_SCENE_STYLESOURCE_HPP

#include <string>

#include "drift/core/scene/StyleLayer.hpp"

namespace drift {
namespace core {
namespace scene {

/// Rules as written, with where (DS-1336): a design's style block, a tool's layer, the agent's or the reader's. `line`
/// is the line of the file the text's first line is, so a problem names the line a person reads.
struct StyleSource {
  StyleLayer layer = StyleLayer::Design;
  std::string file;  ///< where the text is written; "" for a layer no file holds
  int line = 1;      ///< the file's line of the text's first line
  std::string text;  ///< the rules, one a line
};

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_STYLESOURCE_HPP
