#include "drift/core/exec/ExecutorFactory.hpp"

#include "drift/core/exec/PoolExecutor.hpp"
#include "drift/core/exec/SequentialExecutor.hpp"

namespace drift {
namespace core {
namespace exec {

std::unique_ptr<IExecutor> ExecutorFactory::of(std::size_t jobs) {
#ifdef __EMSCRIPTEN__
  (void)jobs;
  return std::make_unique<SequentialExecutor>();  // WebAssembly runs one thread
#else
  if (jobs <= 1) return std::make_unique<SequentialExecutor>();
  return std::make_unique<PoolExecutor>(jobs);
#endif
}

}  // namespace exec
}  // namespace core
}  // namespace drift
