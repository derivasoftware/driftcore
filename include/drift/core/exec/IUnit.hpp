#ifndef DRIFT_CORE_EXEC_IUNIT_HPP
#define DRIFT_CORE_EXEC_IUNIT_HPP

#include <cstddef>

namespace drift {
namespace core {
namespace exec {

/// One piece of a phase, run once per index by an IExecutor. Units of one phase are independent: unit i reads state
/// that is read-only for the whole phase and writes only what belongs to index i (its slot of a Slots<T>), so the
/// result is the same whatever the order or the number of threads. `worker` is the index, in [0, jobs), of the
/// thread running it, so a unit can keep state of its own per worker (a parser per thread, say) and never share it.
/// Sequentially the worker is always 0. No output may depend on it.
class IUnit {
 public:
  virtual ~IUnit() = default;
  virtual void run(std::size_t i, std::size_t worker) const = 0;
};

}  // namespace exec
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_EXEC_IUNIT_HPP
