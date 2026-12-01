#ifndef DRIFT_CORE_MEMORY_COLUMN_HPP
#define DRIFT_CORE_MEMORY_COLUMN_HPP

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "drift/core/memory/Region.hpp"

namespace drift {
namespace core {
namespace memory {

/// One column of a table: rows of a plain T, one after another in a Region of its own, so the column is one
/// contiguous block (a structure of arrays is one Column per field). A row is its uint32 index. It grows by
/// relocation like its region: indices survive, pointers from data() do not. reset() empties it and keeps the block,
/// so the next reload fills it without allocating.
template <class T>
class Column {
  static_assert(Region::holds<T>(), "a Column holds plain data only");

 public:
  explicit Column(std::size_t estimateRows = 16) : region_(sizeof(T) * (estimateRows ? estimateRows : 1)) {}

  // `value` may be a row of this column: each call reads it before allocate can move the block (DS-739)
  std::uint32_t push(const T& value) {
    const std::uint32_t row = size_;
    const T copy = value;
    *region_.at(region_.allocate<T>()) = copy;
    ++size_;
    return row;
  }
  /// n more rows, each `value`; the first one's index
  std::uint32_t append(std::size_t n, const T& value) {
    const std::uint32_t first = size_;
    if (n == 0) return first;
    const T copy = value;
    T* rows = region_.at(region_.allocate<T>(n));
    for (std::size_t i = 0; i < n; ++i) rows[i] = copy;
    size_ += static_cast<std::uint32_t>(n);
    return first;
  }
  /// n more rows copied from `values`; the first one's index
  std::uint32_t append(const T* values, std::size_t n) {
    const std::uint32_t first = size_;
    if (n == 0) return first;
    const T* own = data();
    const bool inside = values >= own && values < own + size_;  // rows of this column: found again after a move
    const std::size_t from = inside ? static_cast<std::size_t>(values - own) : 0;
    T* rows = region_.at(region_.allocate<T>(n));
    std::memcpy(rows, inside ? data() + from : values, sizeof(T) * n);
    size_ += static_cast<std::uint32_t>(n);
    return first;
  }

  T& operator[](std::uint32_t row) { return data()[row]; }
  const T& operator[](std::uint32_t row) const { return data()[row]; }
  T* data() { return region_.at(Offset<T>{0}); }
  const T* data() const { return region_.at(Offset<T>{0}); }
  std::uint32_t size() const { return size_; }
  bool empty() const { return size_ == 0; }

  void reset() {
    region_.reset();
    size_ = 0;
  }
  std::size_t capacityRows() const { return region_.capacity() / sizeof(T); }
  std::size_t highWaterRows() const { return region_.highWater() / sizeof(T); }
  std::size_t relocations() const { return region_.relocations(); }
  const Region& region() const { return region_; }

 private:
  Region region_;
  std::uint32_t size_ = 0;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_COLUMN_HPP
