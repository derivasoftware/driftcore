#include "drift/core/exec/ExecutorFactory.hpp"

#include <algorithm>
#ifndef __EMSCRIPTEN__
#include <thread>
#endif

#include "drift/core/exec/PoolExecutor.hpp"
#include "drift/core/exec/SequentialExecutor.hpp"

namespace drift {
namespace core {
namespace exec {

std::size_t ExecutorFactory::most() {
#ifdef __EMSCRIPTEN__
  return 1;  // WebAssembly runs one thread
#else
  return std::max<std::size_t>(std::thread::hardware_concurrency(), 1);  // 0 when the machine cannot say: one
#endif
}

std::unique_ptr<IExecutor> ExecutorFactory::of(std::size_t jobs) {
  jobs = std::min(jobs, most());  // -j4000 is the machine's threads, not four thousand (REQ-00700-1)
  if (jobs <= 1) return std::make_unique<SequentialExecutor>();
#ifdef __EMSCRIPTEN__
  return std::make_unique<SequentialExecutor>();
#else
  return std::make_unique<PoolExecutor>(jobs);
#endif
}

}  // namespace exec
}  // namespace core
}  // namespace drift
