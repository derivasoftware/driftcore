#ifndef DRIFT_CORE_MEMORY_REGION_HPP
#define DRIFT_CORE_MEMORY_REGION_HPP

#include <cstddef>
#include <cstdint>
#include <memory>
#include <type_traits>

#include "drift/core/memory/Offset.hpp"

namespace drift {
namespace core {
namespace memory {

/// One contiguous block of plain data, addressed by Offset (the Owner's layout principle): a run's tables, ids and
/// relations live in it as trivially copyable values, so the block can be copied or mapped as is. Its first size is
/// an estimate (what the last run's high water said, say); when an allocation does not fit, the block is replaced by
/// one twice as large and the bytes copied: offsets survive that, pointers taken with at() do not. mark() and
/// rewind() undo what was allocated since a mark (backtracking); reset() empties it and keeps the block for the next
/// run. A region holds at most 4 GiB, the reach of a 32-bit offset.
class Region {
 public:
  explicit Region(std::size_t estimate);
  Region(const Region& other);  ///< a copy of the block's used bytes: plain data copies as bytes (a snapshot)
  Region& operator=(const Region& other);
  Region(Region&&) noexcept = default;
  Region& operator=(Region&&) noexcept = default;

  /// Whether a Region may hold a T: plain data (trivially copyable), aligned at most as std::max_align_t, its block's.
  template <class T>
  static constexpr bool holds() {
    return std::is_trivially_copyable<T>::value && alignof(T) <= alignof(std::max_align_t);
  }

  /// Room for n contiguous T, aligned for T; its offset, or std::length_error past 4 GiB.
  template <class T>
  Offset<T> allocate(std::size_t n = 1) {
    static_assert(holds<T>(), "a Region holds plain data only: trivially copyable, aligned up to std::max_align_t");
    return Offset<T>{place(sizeof(T) * n, alignof(T))};
  }

  /// The T at an offset; valid until the next allocate() (which may move the block).
  template <class T>
  T* at(Offset<T> offset) {
    return reinterpret_cast<T*>(block_.get() + offset.bytes);
  }
  template <class T>
  const T* at(Offset<T> offset) const {
    return reinterpret_cast<const T*>(block_.get() + offset.bytes);
  }

  std::uint32_t mark() const { return used_; }
  void rewind(std::uint32_t mark);  ///< undo every allocation made after the mark
  void reset() { rewind(0); }

  const std::byte* data() const { return block_.get(); }  ///< the one block, as it is
  std::size_t used() const { return used_; }
  std::size_t capacity() const { return capacity_; }
  std::size_t highWater() const { return highWater_; }      ///< the most it held: the next run's estimate
  std::size_t relocations() const { return relocations_; }  ///< how often it grew

 private:
  std::uint32_t place(std::size_t bytes, std::size_t alignment);
  void grow(std::size_t needed);

  std::unique_ptr<std::byte[]> block_;
  std::size_t capacity_ = 0;
  std::uint32_t used_ = 0;
  std::size_t highWater_ = 0;
  std::size_t relocations_ = 0;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_REGION_HPP
