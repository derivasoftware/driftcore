#ifndef DRIFT_CORE_MEMORY_OFFSET_HPP
#define DRIFT_CORE_MEMORY_OFFSET_HPP

#include <cstdint>

namespace drift {
namespace core {
namespace memory {

/// Where a T sits in a Region: its distance in bytes from the region's start, never a raw pointer, so it stays valid
/// when the region grows by relocation, is copied, or is mapped somewhere else as one block (the layout
/// principle, BOK-00007-1: data a GPU could take as is). Plain data: trivially copyable, four bytes.
template <class T>
struct Offset {
  static constexpr std::uint32_t noPlace() noexcept { return 0xFFFFFFFFu; }  ///< the default: no place
  std::uint32_t bytes = noPlace();

  bool valid() const noexcept { return bytes != noPlace(); }
  bool operator==(Offset other) const noexcept { return bytes == other.bytes; }
  bool operator!=(Offset other) const noexcept { return bytes != other.bytes; }
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_OFFSET_HPP
