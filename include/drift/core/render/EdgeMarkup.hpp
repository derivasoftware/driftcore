#ifndef DRIFTCORE_RENDER_EDGEMARKUP_HPP
#define DRIFTCORE_RENDER_EDGEMARKUP_HPP

#include <string>

#include "drift/core/render/Layout.hpp"

namespace drift {
namespace core {
namespace render {

/// An edge drawn in SVG (DS-371): its path and its label, written apart so the labels go above every path.
struct EdgeMarkup {
  std::string path;
  std::string label;
  Rect labelBox{};          ///< the area its label covers, when it has one (DS-891)
  bool hasLabel = false;
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_EDGEMARKUP_HPP
