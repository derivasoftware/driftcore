#ifndef DRIFT_CORE_EXEC_EXECUTORFACTORY_HPP
#define DRIFT_CORE_EXEC_EXECUTORFACTORY_HPP

#include <cstddef>
#include <memory>

#include "drift/core/exec/IExecutor.hpp"

namespace drift {
namespace core {
namespace exec {

/// The catalogue of executors: of(jobs) gives the SequentialExecutor when jobs <= 1 or in a WebAssembly build, and a
/// PoolExecutor of that many threads otherwise. The default is one job: sequential unless more are asked for.
class ExecutorFactory {
 public:
  /// At most most() jobs (REQ-00700-1): more are asked as that many, with the same result.
  static std::unique_ptr<IExecutor> of(std::size_t jobs = 1);
  /// The most jobs an executor runs: the machine's hardware threads, at least one; one in WebAssembly.
  static std::size_t most();
};

}  // namespace exec
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_EXEC_EXECUTORFACTORY_HPP
