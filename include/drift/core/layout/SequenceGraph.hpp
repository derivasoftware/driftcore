#ifndef DRIFTCORE_LAYOUT_SEQUENCEGRAPH_HPP
#define DRIFTCORE_LAYOUT_SEQUENCEGRAPH_HPP

#include <vector>

#include "drift/core/layout/SequenceBlock.hpp"
#include "drift/core/layout/SequenceLane.hpp"
#include "drift/core/layout/SequenceMessage.hpp"

namespace drift {
namespace core {
namespace layout {

/// A sequence to place (DS-464), knowing nothing of what it stands for: its lanes in the order written, its messages
/// in the order of their rows, and its frames.
struct SequenceGraph {
  std::vector<SequenceLane> lanes;
  std::vector<SequenceMessage> messages;
  std::vector<SequenceBlock> blocks;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_SEQUENCEGRAPH_HPP
