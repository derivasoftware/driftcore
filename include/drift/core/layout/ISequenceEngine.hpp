#ifndef DRIFTCORE_LAYOUT_ISEQUENCEENGINE_HPP
#define DRIFTCORE_LAYOUT_ISEQUENCEENGINE_HPP

#include "drift/core/layout/SequenceGraph.hpp"
#include "drift/core/layout/SequencePlacement.hpp"

namespace drift {
namespace core {
namespace layout {

/// A sequence engine (DS-464): a sequence graph in, where its lanes, rows and frames land out.
class ISequenceEngine {
 public:
  virtual ~ISequenceEngine() = default;
  /// Each lane, message, frame and divider of `graph` placed; the same graph is placed the same way every time.
  virtual SequencePlacement place(const SequenceGraph& graph) const = 0;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_ISEQUENCEENGINE_HPP
