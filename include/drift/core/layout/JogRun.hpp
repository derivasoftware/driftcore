#ifndef DRIFTCORE_LAYOUT_JOGRUN_HPP
#define DRIFTCORE_LAYOUT_JOGRUN_HPP

namespace drift {
namespace core {
namespace layout {

/// A jog whose run may be drawn anywhere in [left, right], heading from `upper`, the x of its upper end, to `lower`,
/// that of its lower end (DS-352).
struct JogRun {
  int upper = 0;
  int lower = 0;
  int left = 0;
  int right = 0;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_JOGRUN_HPP
