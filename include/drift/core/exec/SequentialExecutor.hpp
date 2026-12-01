#ifndef DRIFT_CORE_EXEC_SEQUENTIALEXECUTOR_HPP
#define DRIFT_CORE_EXEC_SEQUENTIALEXECUTOR_HPP

#include <cstddef>

#include "drift/core/exec/IExecutor.hpp"

namespace drift {
namespace core {
namespace exec {

/// -j1: runs i = 0..n-1 in order on the calling thread. The only executor in WebAssembly.
class SequentialExecutor : public IExecutor {
 public:
  void forEach(std::size_t n, const IUnit& unit) const override;
  std::size_t jobs() const override;
};

}  // namespace exec
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_EXEC_SEQUENTIALEXECUTOR_HPP
