#ifndef DRIFT_CORE_MEMORY_REGIONREWIND_HPP
#define DRIFT_CORE_MEMORY_REGIONREWIND_HPP

#include <cstdint>

#include "drift/core/memory/Region.hpp"

namespace drift {
namespace core {
namespace memory {

/// Rewinds a Region to where it was when made, as it goes out of scope: one backtracking step. Its destructor never
/// throws; a reset of the region under it is a misuse. Not for: crossing a reset.
class RegionRewind {
 public:
  explicit RegionRewind(Region& region) noexcept : region_(region), mark_(region.mark()) {}
  RegionRewind(RegionRewind&&) = delete;  // and so no copy and no assignment
  ~RegionRewind() { region_.rewind(mark_); }

 private:
  Region& region_;
  std::uint32_t mark_;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_REGIONREWIND_HPP
