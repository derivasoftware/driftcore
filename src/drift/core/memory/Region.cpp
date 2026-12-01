#include "drift/core/memory/Region.hpp"

#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace drift {
namespace core {
namespace memory {

namespace {
constexpr std::size_t kReach = 0xFFFFFFFFu;  // the last byte a 32-bit offset can name, kept for Offset::noPlace()
}

Region::Region(std::size_t estimate)
    : block_(new std::byte[std::max<std::size_t>(estimate, 64)]), capacity_(std::max<std::size_t>(estimate, 64)) {}

Region::Region(const Region& other)
    : block_(new std::byte[other.capacity_]), capacity_(other.capacity_), used_(other.used_),
      highWater_(other.highWater_), relocations_(other.relocations_) {
  std::memcpy(block_.get(), other.block_.get(), used_);
}

Region& Region::operator=(const Region& other) {
  if (this != &other) {
    Region copy(other);
    *this = std::move(copy);
  }
  return *this;
}

std::uint32_t Region::place(std::size_t bytes, std::size_t alignment) {
  const std::size_t start = (used_ + alignment - 1) / alignment * alignment;
  if (start + bytes > kReach) throw std::length_error("a Region holds at most 4 GiB");
  if (start + bytes > capacity_) grow(start + bytes);
  used_ = static_cast<std::uint32_t>(start + bytes);
  highWater_ = std::max<std::size_t>(highWater_, used_);
  return static_cast<std::uint32_t>(start);
}

void Region::grow(std::size_t needed) {
  std::size_t size = capacity_;
  while (size < needed) size = std::min(size * 2, kReach);
  std::unique_ptr<std::byte[]> bigger(new std::byte[size]);
  std::memcpy(bigger.get(), block_.get(), used_);  // plain data: the bytes are the values
  block_ = std::move(bigger);
  capacity_ = size;
  ++relocations_;
}

void Region::rewind(std::uint32_t mark) {
  if (mark > used_) throw std::logic_error("a Region rewinds to a mark it has passed, not one ahead of it");
  used_ = mark;
}

}  // namespace memory
}  // namespace core
}  // namespace drift
