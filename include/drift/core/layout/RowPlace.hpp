#ifndef DRIFTCORE_LAYOUT_ROWPLACE_HPP
#define DRIFTCORE_LAYOUT_ROWPLACE_HPP

namespace drift {
namespace core {
namespace layout {

/// Where a row lands (DS-464): its top, the line its message's arrow runs on, and its bottom, in the sink's units.
struct RowPlace {
  int top = 0;
  int line = 0;
  int bottom = 0;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_ROWPLACE_HPP
