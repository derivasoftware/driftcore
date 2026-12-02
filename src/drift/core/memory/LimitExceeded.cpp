#include "drift/core/memory/LimitExceeded.hpp"

#include <utility>

namespace drift {
namespace core {
namespace memory {

LimitExceeded::LimitExceeded(std::string type, std::size_t limit, std::size_t requested)
    : std::length_error("drift::core::memory: " + type + " holds at most " + std::to_string(limit) + ", asked for " +
                        std::to_string(requested)),
      type_(std::move(type)),
      limit_(limit),
      requested_(requested) {}

}  // namespace memory
}  // namespace core
}  // namespace drift
