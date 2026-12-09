#ifndef DRIFTCORE_RENDER_SEQUENCEFRAME_HPP
#define DRIFTCORE_RENDER_SEQUENCEFRAME_HPP

#include <string>
#include <vector>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/SequenceDivider.hpp"

namespace drift {
namespace core {
namespace render {

/// Where a frame of a sequence lands (DS-400): the messages it spans, its four sides and its elses.
struct SequenceFrame {
  const IrNode* node = nullptr;  ///< the frame, in the figure's document
  int first = 0;
  int last = 0;
  int top = 0;
  int bottom = 0;
  int left = 0;
  int right = 0;
  std::vector<SequenceDivider> dividers;
  /// its label, its kind and its condition, in the lines it is drawn on: one, as written, unless the drawing is bounded
  /// and it had to wrap (DS-904); empty means its label as written
  std::vector<std::string> labelLines;
  /// a closed frame (DS-1024): it stands over named lifelines on a row of its own and holds no message; its kind is in
  /// its tab and its label in its body, centred, where a frame round messages writes its condition beside its tab
  bool closed = false;
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_SEQUENCEFRAME_HPP
