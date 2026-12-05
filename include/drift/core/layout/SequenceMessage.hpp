#ifndef DRIFTCORE_LAYOUT_SEQUENCEMESSAGE_HPP
#define DRIFTCORE_LAYOUT_SEQUENCEMESSAGE_HPP

#include <cstddef>

namespace drift {
namespace core {
namespace layout {

/// A message of a sequence graph (DS-464): the lanes it runs from and to (the same for a message to itself), how long
/// its label is, in characters, and the row it is drawn on.
struct SequenceMessage {
  std::size_t from = 0;
  std::size_t to = 0;
  std::size_t labelLength = 0;  ///< the characters of its widest line
  int row = 0;
  int lines = 1;  ///< the lines its label is written on, last so a message written {from, to, length, row} keeps them (DS-852)
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_SEQUENCEMESSAGE_HPP
