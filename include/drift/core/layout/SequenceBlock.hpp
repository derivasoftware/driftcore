#ifndef DRIFTCORE_LAYOUT_SEQUENCEBLOCK_HPP
#define DRIFTCORE_LAYOUT_SEQUENCEBLOCK_HPP

#include <cstddef>
#include <vector>

namespace drift {
namespace core {
namespace layout {

/// A frame of a sequence graph (DS-464): the rows it spans, how long its kind and its condition are, in characters, and
/// the row each of its elses comes before.
struct SequenceBlock {
  int first = 0;
  int last = 0;
  std::size_t classifierLength = 0;
  std::size_t labelLength = 0;
  std::vector<int> dividers;
  std::size_t dividerLength = 0;  ///< the longest of its elses' labels, in characters
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_SEQUENCEBLOCK_HPP
