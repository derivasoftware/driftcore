#ifndef DRIFTCORE_LAYOUT_SEQUENCEBLOCK_HPP
#define DRIFTCORE_LAYOUT_SEQUENCEBLOCK_HPP

#include <cstddef>
#include <vector>

namespace drift {
namespace core {
namespace layout {

/// A frame of a sequence graph (DS-464): the rows it spans, how long its kind and its condition are, in characters, and
/// the row each of its elses comes before; its condition may be written on more lines than one (DS-904).
struct SequenceBlock {
  int first = 0;
  int last = 0;
  std::size_t classifierLength = 0;
  std::size_t labelLength = 0;  ///< the characters of its condition's widest line
  std::vector<int> dividers;
  std::size_t dividerLength = 0;  ///< the longest of its elses' labels, in characters
  int lines = 1;  ///< the lines its condition is written on, last so a block written as before keeps one (DS-904)
  /// the lanes a closed frame stands over (DS-1024): it holds no message, stands on its row alone (first == last) and
  /// spans from the leftmost of them to the rightmost. Empty for a frame round the messages of its rows.
  std::vector<std::size_t> over;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_SEQUENCEBLOCK_HPP
