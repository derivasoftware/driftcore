#ifndef DRIFT_CORE_EXEC_IEXECUTOR_HPP
#define DRIFT_CORE_EXEC_IEXECUTOR_HPP

#include <cstddef>

#include "drift/core/exec/IUnit.hpp"

namespace drift {
namespace core {
namespace exec {

/// Runs a phase of independent units. It knows nothing of what it runs: forEach calls unit.run(i) once for each i in
/// [0, n) and returns after every unit has finished. If units throw, every unit still runs, and the exception of the
/// lowest index is rethrown at the end, so the error is the same at any number of jobs. Built once per process and
/// handed down by const&; a unit must not call forEach on the executor that runs it.
class IExecutor {
 public:
  virtual ~IExecutor() = default;
  virtual void forEach(std::size_t n, const IUnit& unit) const = 0;
  virtual std::size_t jobs() const = 0;
};

}  // namespace exec
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_EXEC_IEXECUTOR_HPP
