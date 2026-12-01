#ifndef DRIFT_CORE_MEMORY_COLUMN_HPP
#define DRIFT_CORE_MEMORY_COLUMN_HPP

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <utility>

#include "drift/core/memory/BlockSource.hpp"
#include "drift/core/memory/LimitExceeded.hpp"
#include "drift/core/memory/Misuse.hpp"
#include "drift/core/memory/Region.hpp"

namespace drift {
namespace core {
namespace memory {

/// One field of a table: rows of a plain T one after another in a Region of its own; a row is its uint32 index. It
/// grows by doubling, so rows keep their index and pointers do not; a reset keeps the block for the next reload. A
/// row of the column may be the argument of push or append (DS-739). Not for: non-trivial T; rows that must not move.
template <class T>
class Column {
  static_assert(Region::holds<T>(), "a Column holds plain data only");

 public:
  explicit Column(std::size_t estimateRows = 0) : region_(bytesFor(estimateRows)) {}
  Column(const Column&) = default;
  Column& operator=(const Column&) = default;
  Column(Column&& other) noexcept : region_(std::move(other.region_)), size_(std::exchange(other.size_, 0)) {}
  Column& operator=(Column&& other) noexcept {
    region_ = std::move(other.region_);
    size_ = std::exchange(other.size_, 0);
    return *this;
  }

  std::uint32_t push(const T& value) {
    const T copy = value;  // value may be a row: read before the block can move
    rowsFor(1);
    *region_.at(region_.template allocate<T>(1)) = copy;
    return size_++;
  }
  /// n more rows, each `value` (which may be a row); the first one's index
  std::uint32_t append(std::size_t n, const T& value) {
    const T copy = value;
    const std::uint32_t first = size_;
    if (n == 0) return first;
    rowsFor(n);
    T* rows = region_.at(region_.template allocate<T>(n));
    const auto count = static_cast<std::uint32_t>(n);  // within the row limit once rowsFor has passed
    for (std::uint32_t i = 0; i < count; ++i) rows[i] = copy;
    size_ += static_cast<std::uint32_t>(n);
    return first;
  }
  /// n more rows copied from `values`: wholly among this column's rows, or wholly outside its block
  std::uint32_t append(const T* values, std::size_t n) {
    const std::uint32_t first = size_;
    if (n == 0) return first;
    const T* rows = data();
    const T* end = rows + capacityRows();
    const bool among = rows != nullptr && std::greater_equal<const T*>()(values, rows) &&
                       std::less_equal<const T*>()(values + n, rows + size_);
    const bool outside = rows == nullptr || std::less_equal<const T*>()(values + n, rows) ||
                         std::greater_equal<const T*>()(values, end);
    DRIFT_MEMORY_EXPECT(among || outside, "Column::append",
                        "a range neither wholly among the rows nor wholly outside the block");
    static_cast<void>(outside);  // read only by the check
    const std::size_t from = among ? static_cast<std::size_t>(values - rows) : 0;
    rowsFor(n);
    T* into = region_.at(region_.template allocate<T>(n));
    std::memcpy(into, among ? data() + from : values, sizeof(T) * n);  // found again after a move
    size_ += static_cast<std::uint32_t>(n);
    return first;
  }
  /// room for `rows` rows in one growth
  void reserve(std::size_t rows) {
    if (rows <= size_) return;
    rowsFor(rows - size_);
    const std::uint32_t mark = region_.mark();
    region_.template allocate<T>(rows - size_);
    region_.rewind(mark);
  }
  /// keeps the rows below `rows` and the block
  void truncate(std::uint32_t rows) noexcept {
    DRIFT_MEMORY_EXPECT(rows <= size_, "Column::truncate", "a truncate past the size");
    if (rows >= size_) return;
    region_.rewind(static_cast<std::uint32_t>(sizeof(T) * rows));
    size_ = rows;
  }

  T& operator[](std::uint32_t row) noexcept {
    DRIFT_MEMORY_EXPECT(row < size_, "Column::operator[]", "a row past the size");
    return data()[row];
  }
  const T& operator[](std::uint32_t row) const noexcept {
    DRIFT_MEMORY_EXPECT(row < size_, "Column::operator[]", "a row past the size");
    return data()[row];
  }
  T* data() noexcept { return reinterpret_cast<T*>(const_cast<std::byte*>(region_.data())); }
  const T* data() const noexcept { return reinterpret_cast<const T*>(region_.data()); }
  std::uint32_t size() const noexcept { return size_; }
  bool empty() const noexcept { return size_ == 0; }

  void reset() noexcept {
    region_.reset();
    size_ = 0;
  }
  std::size_t capacityRows() const noexcept { return region_.capacity() / sizeof(T); }
  std::size_t highWaterRows() const noexcept { return region_.highWater() / sizeof(T); }
  std::size_t relocations() const noexcept { return region_.relocations(); }

 private:
  // the bytes of an estimate, held to the row limit and to size_t
  static std::size_t bytesFor(std::size_t rows) {
    const std::size_t limit = BlockSource::reach(Reach::ColumnRows);
    if (rows > limit || rows > static_cast<std::size_t>(-1) / sizeof(T)) throw LimitExceeded("Column", limit, rows);
    return rows * sizeof(T);
  }
  // n more rows within the row limit (the Region holds the bytes to its own)
  void rowsFor(std::size_t n) const {
    const std::size_t limit = BlockSource::reach(Reach::ColumnRows);
    if (n > limit - size_) throw LimitExceeded("Column", limit, n > static_cast<std::size_t>(-1) - size_ ? n : size_ + n);
  }

  Region region_;
  std::uint32_t size_ = 0;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_COLUMN_HPP
