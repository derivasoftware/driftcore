#ifndef DRIFTCORE_LAYOUT_TABLETEXT_HPP
#define DRIFTCORE_LAYOUT_TABLETEXT_HPP

#include <cstddef>
#include <vector>

namespace drift {
namespace core {
namespace layout {

/// A text of a table to place (DS-464): how long each of its words is, in characters. A cell longer than the wrap goes
/// on more lines, broken between words.
struct TableText {
  std::vector<std::size_t> words;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_TABLETEXT_HPP
