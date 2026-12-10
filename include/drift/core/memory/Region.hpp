#ifndef DRIFT_CORE_MEMORY_REGION_HPP
#define DRIFT_CORE_MEMORY_REGION_HPP

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "drift/core/memory/BlockSource.hpp"
#include "drift/core/memory/Misuse.hpp"
#include "drift/core/memory/Offset.hpp"
#include "drift/core/memory/Poison.hpp"

namespace drift {
namespace core {
namespace memory {

/// One contiguous block of plain data, aligned to 64 bytes and addressed by Offset (the Owner's layout principle,
/// BOK-00007-1): what a run computes, as values a copy, a dump or another device reads as they are. Its first block is
/// an estimate; it grows by doubling and copying, so offsets survive a growth and pointers do not. Every byte past what
/// it holds is zero (D4). It is rewound to a mark, reset or trimmed instead of freed. design/ds/memory.ds holds the
/// invalidation table for every handle it gives. Not for: values that hold pointers; values that must not move.
class Region {
 public:
  static constexpr std::size_t kBlockAlignment = BlockSource::kAlignment;
  static constexpr std::size_t kMinimum = 64;

  explicit Region(std::size_t estimate = kMinimum);
  Region(const Region& other);
  Region(Region&& other) noexcept;
  Region& operator=(const Region& other);
  Region& operator=(Region&& other) noexcept;
  ~Region();

  /// Whether a Region may hold a T: trivially copyable, no pointer, aligned at most to 64 bytes (CST-00015-2).
  template <class T>
  static constexpr bool holds() noexcept {
    return std::is_trivially_copyable<T>::value && !std::is_pointer<T>::value && alignof(T) <= kBlockAlignment;
  }

  /// Room for n values of T, zero-filled and aligned for T; noPlace() for n = 0. LimitExceeded past the reach,
  /// std::bad_alloc when the block source has no larger block; either leaves the region as it was.
  template <class T>
  Offset<T> allocate(std::size_t n = 1) {
    static_assert(holds<T>(), "a Region holds plain data only: trivially copyable, no pointer, aligned up to 64");
    if (n == 0) return Offset<T>{};
    return Offset<T>{place(n, sizeof(T), alignof(T))};
  }

  /// The values at an offset; valid until the next allocate, append, trim, reset or move (see the table).
  template <class T>
  T* at(Offset<T> offset) noexcept {
    Misuse::expect(inside(offset.bytes, sizeof(T)), "Region::at", "an offset past what the region holds");
    return reinterpret_cast<T*>(block_ + offset.bytes);
  }
  template <class T>
  const T* at(Offset<T> offset) const noexcept {
    Misuse::expect(inside(offset.bytes, sizeof(T)), "Region::at", "an offset past what the region holds");
    return reinterpret_cast<const T*>(block_ + offset.bytes);
  }

  /// Room for `bytes` in all, in one growth if it needs one; the use and the high water are unchanged.
  void reserve(std::size_t bytes);

  /// Appends another region's bytes at the next multiple of 64 and answers that base: other's offset o is base + o
  /// here. A region may append itself (what it held before).
  std::uint32_t append(const Region& other);

  std::uint32_t mark() const noexcept { return used_; }
  void rewind(std::uint32_t mark) noexcept;  ///< never forward: a mark ahead is a misuse
  void reset() noexcept { rewind(0); }
  void trim();  ///< the block down to max(estimate, use)

  std::byte* data() noexcept { return block_; }
  const std::byte* data() const noexcept { return block_; }
  std::size_t used() const noexcept { return used_; }
  std::size_t capacity() const noexcept { return capacity_; }
  std::size_t highWater() const noexcept { return highWater_; }
  std::size_t relocations() const noexcept { return relocations_; }

  bool operator==(const Region& other) const noexcept;
  bool operator!=(const Region& other) const noexcept { return !(*this == other); }

 private:
  bool inside(std::uint32_t bytes, std::size_t size) const noexcept {
    return bytes != Offset<char>::noPlace() && size <= used_ && bytes <= used_ - size;
  }
  static std::size_t alignUp(std::size_t value, std::size_t alignment) noexcept {
    return (value + alignment - 1) / alignment * alignment;  // value is below the reach: no wrap
  }
  /// count values of size bytes at the alignment: in the block when they fit it and the block is within the reach,
  /// inline, as a column's row takes it; otherwise placeGrowing, which checks the reach and grows (DS-1056)
  std::uint32_t place(std::size_t count, std::size_t size, std::size_t alignment) {
    const std::size_t start = alignUp(used_, alignment);
    if (start <= capacity_ && count <= (capacity_ - start) / size && capacity_ <= BlockSource::reach(Reach::RegionBytes)) {
      const std::size_t end = start + count * size;
      Poison::clear(block_ + used_, end - used_);  // the padding and the place: held now
      used_ = static_cast<std::uint32_t>(end);
      highWater_ = highWater_ < end ? end : highWater_;
      return static_cast<std::uint32_t>(start);
    }
    return placeGrowing(count, size, alignment);
  }
  std::uint32_t placeGrowing(std::size_t count, std::size_t size, std::size_t alignment);
  void grow(std::size_t needed);
  std::size_t firstBlock() const noexcept;

  std::byte* block_ = nullptr;
  std::size_t estimate_ = kMinimum;
  std::size_t capacity_ = 0;
  std::uint32_t used_ = 0;
  std::size_t highWater_ = 0;
  std::size_t relocations_ = 0;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_REGION_HPP
