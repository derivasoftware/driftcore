#include "drift/core/exec/SequentialExecutor.hpp"

#include <exception>

namespace drift {
namespace core {
namespace exec {

void SequentialExecutor::forEach(std::size_t n, const IUnit& unit) const {
  std::exception_ptr first;  // in index order, the first error is the lowest index's
  for (std::size_t i = 0; i < n; ++i) {
    try {
      unit.run(i, 0);  // one worker: the calling thread
    } catch (...) {
      if (!first) first = std::current_exception();
    }
  }
  if (first) std::rethrow_exception(first);
}

std::size_t SequentialExecutor::jobs() const { return 1; }

}  // namespace exec
}  // namespace core
}  // namespace drift
