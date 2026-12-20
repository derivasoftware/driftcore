#ifndef DRIFTCORE_SCENE_STYLELAYER_HPP
#define DRIFTCORE_SCENE_STYLELAYER_HPP

namespace drift {
namespace core {
namespace scene {

/// A layer of the presentation layer (DS-1336), in the order they apply: a rule of a later layer wins over any rule of
/// an earlier one, whatever their specificity. The core's look, the tool's words, the design's style blocks, the
/// agent's marks and the reader's own choices in the page.
enum class StyleLayer { Core, Tool, Design, Agent, Reader };

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_STYLELAYER_HPP
