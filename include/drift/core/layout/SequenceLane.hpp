#ifndef DRIFTCORE_LAYOUT_SEQUENCELANE_HPP
#define DRIFTCORE_LAYOUT_SEQUENCELANE_HPP

#include <cstddef>

namespace drift {
namespace core {
namespace layout {

/// A lane of a sequence graph (DS-464): how long its head's label is, in characters, and whether it is an actor, whose
/// head is a figure rather than a box.
struct SequenceLane {
  std::size_t labelLength = 0;
  bool actor = false;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_SEQUENCELANE_HPP
