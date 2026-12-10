#include "drift/core/memory/Region.hpp"

#include <algorithm>
#include <cstring>
#include <limits>
#include <utility>

#include "drift/core/memory/LimitExceeded.hpp"
#include "drift/core/memory/Poison.hpp"

namespace drift {
namespace core {
namespace memory {

std::size_t Region::firstBlock() const noexcept {
  return std::min(std::max(estimate_, kMinimum), BlockSource::reach(Reach::RegionBytes));
}

Region::Region(std::size_t estimate) : estimate_(estimate) {
  capacity_ = firstBlock();
  block_ = BlockSource::take(capacity_);
  Poison::bytes(block_, capacity_);  // nothing held yet: every byte is spare room
}

Region::Region(const Region& other) : estimate_(other.estimate_) {
  const std::size_t capacity = std::max(firstBlock(), static_cast<std::size_t>(other.used_));
  block_ = BlockSource::take(capacity);
  capacity_ = capacity;
  Poison::bytes(block_ + other.used_, capacity - other.used_);
  if (other.used_ != 0) std::memcpy(block_, other.block_, other.used_);
  used_ = other.used_;
  highWater_ = other.used_;
}

Region::Region(Region&& other) noexcept
    : block_(other.block_),
      estimate_(other.estimate_),
      capacity_(other.capacity_),
      used_(other.used_),
      highWater_(other.highWater_),
      relocations_(other.relocations_) {
  other.block_ = nullptr;  // the source is a new region with no block yet
  other.capacity_ = 0;
  other.used_ = 0;
  other.highWater_ = 0;
  other.relocations_ = 0;
}

Region& Region::operator=(const Region& other) {
  if (this != &other) {
    Region copy(other);  // may throw: this is untouched until it has succeeded
    *this = std::move(copy);
  }
  return *this;
}

Region& Region::operator=(Region&& other) noexcept {
  if (this != &other) {
    Poison::clear(block_, capacity_);
    BlockSource::give(block_, capacity_);
    block_ = std::exchange(other.block_, nullptr);
    estimate_ = other.estimate_;
    capacity_ = std::exchange(other.capacity_, 0);
    used_ = std::exchange(other.used_, 0);
    highWater_ = std::exchange(other.highWater_, 0);
    relocations_ = std::exchange(other.relocations_, 0);
  }
  return *this;
}

Region::~Region() {
  Poison::clear(block_, capacity_);
  BlockSource::give(block_, capacity_);
}

std::uint32_t Region::placeGrowing(std::size_t count, std::size_t size, std::size_t alignment) {
  const std::size_t reach = BlockSource::reach(Reach::RegionBytes);
  const std::size_t start = alignUp(used_, alignment);
  if (start > reach || count > (reach - start) / size) {
    const std::size_t asked = count > (std::numeric_limits<std::size_t>::max() - start) / size
                                  ? std::numeric_limits<std::size_t>::max()
                                  : start + count * size;
    throw LimitExceeded("Region", reach, asked);
  }
  const std::size_t end = start + count * size;
  if (end > capacity_) grow(end);
  Poison::clear(block_ + used_, end - used_);  // the padding and the place: held now
  used_ = static_cast<std::uint32_t>(end);
  highWater_ = std::max<std::size_t>(highWater_, used_);
  return static_cast<std::uint32_t>(start);
}

void Region::grow(std::size_t needed) {
  const std::size_t reach = BlockSource::reach(Reach::RegionBytes);
  std::size_t size = capacity_ != 0 ? capacity_ : firstBlock();
  while (size < needed) size = size > reach / 2 ? reach : size * 2;
  std::byte* bigger = BlockSource::take(size);  // may throw: nothing has changed yet
  Poison::bytes(bigger + used_, size - used_);
  if (used_ != 0) std::memcpy(bigger, block_, used_);
  Poison::clear(block_, capacity_);
  BlockSource::give(block_, capacity_);
  const bool first = block_ == nullptr;
  block_ = bigger;
  capacity_ = size;
  if (!first) ++relocations_;
}

std::uint32_t Region::append(const Region& other) {
  const std::size_t bytes = other.used_;
  const std::size_t reach = BlockSource::reach(Reach::RegionBytes);
  const std::size_t base = alignUp(used_, kBlockAlignment);
  if (base > reach || bytes > reach - base) throw LimitExceeded("Region", reach, base + bytes);
  const std::size_t end = base + bytes;  // an empty region still moves the use to its base
  if (end > capacity_) grow(end);        // other may be this region: its bytes are still at the block's start
  Poison::clear(block_ + used_, end - used_);
  if (bytes != 0) std::memcpy(block_ + base, other.block_, bytes);
  used_ = static_cast<std::uint32_t>(end);
  highWater_ = std::max<std::size_t>(highWater_, used_);
  return static_cast<std::uint32_t>(base);
}

void Region::rewind(std::uint32_t mark) noexcept {
  Misuse::expect(mark <= used_, "Region::rewind", "a mark ahead of where the region stands");
  if (mark < used_) {
    std::memset(block_ + mark, 0, used_ - mark);  // every byte past the use is zero (D4)
    Poison::bytes(block_ + mark, used_ - mark);   // and poisoned: a stale handle's read is reported (R)
    used_ = mark;
  }
}

void Region::trim() {
  const std::size_t target = std::max(firstBlock(), static_cast<std::size_t>(used_));
  if (block_ == nullptr || target >= capacity_) return;
  std::byte* smaller = BlockSource::take(target);
  Poison::bytes(smaller + used_, target - used_);
  if (used_ != 0) std::memcpy(smaller, block_, used_);
  Poison::clear(block_, capacity_);
  BlockSource::give(block_, capacity_);
  block_ = smaller;
  capacity_ = target;
}

void Region::reserve(std::size_t bytes) {
  const std::size_t reach = BlockSource::reach(Reach::RegionBytes);
  if (bytes > reach) throw LimitExceeded("Region", reach, bytes);
  if (bytes > capacity_) grow(bytes);
}

bool Region::operator==(const Region& other) const noexcept {
  return used_ == other.used_ && (used_ == 0 || std::memcmp(block_, other.block_, used_) == 0);
}

}  // namespace memory
}  // namespace core
}  // namespace drift
