#include "drift/core/memory/Arena.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <new>

#include "drift/core/memory/BlockSource.hpp"
#include "drift/core/memory/Misuse.hpp"

namespace drift {
namespace core {
namespace memory {

namespace {
constexpr std::size_t kMax = std::numeric_limits<std::size_t>::max();

std::size_t roundUp(std::size_t value, std::size_t step) noexcept { return (value + step - 1) / step * step; }

// the bytes from `used` that a request of `bytes` at `alignment` needs in a chunk at `base`: its padding plus its
// size; kMax when it cannot fit in `size`
std::size_t fit(const std::byte* base, std::size_t size, std::size_t used, std::size_t bytes,
                std::size_t alignment) noexcept {
  const std::uintptr_t at = reinterpret_cast<std::uintptr_t>(base) + used;
  const std::size_t pad = (alignment - at % alignment) % alignment;
  if (used > size || pad > size - used || bytes > size - used - pad) return kMax;
  return pad + bytes;
}
}  // namespace

Arena::Arena(std::size_t estimate) {
  const std::size_t size = roundUp(std::max(estimate, kMinimumChunk), BlockSource::kAlignment);
  chunks_.reserve(4);
  chunks_.push_back(ArenaChunk{BlockSource::take(size), size, 0});
  nextSize_ = size * 2;
}

Arena::~Arena() {
  for (const ArenaChunk& chunk : chunks_) BlockSource::give(chunk.bytes, chunk.size);
}

void* Arena::do_allocate(std::size_t bytes, std::size_t alignment) {
  DRIFT_MEMORY_EXPECT(alignment != 0 && (alignment & (alignment - 1)) == 0 && alignment <= kMaxAlignment,
                      "Arena::allocate", "an alignment that is not a power of two up to 4 KiB");
  if (bytes > kMax - alignment) throw std::bad_alloc();
  // where the request goes, decided before anything changes: the current chunk, a kept one after it, or a new one
  std::size_t chunk = current_;
  std::size_t from = used_;
  std::size_t need = fit(chunks_[chunk].bytes, chunks_[chunk].size, from, bytes, alignment);
  while (need == kMax && chunk + 1 < chunks_.size()) {
    ++chunk;
    from = 0;
    need = fit(chunks_[chunk].bytes, chunks_[chunk].size, 0, bytes, alignment);
  }
  if (need == kMax) {
    const std::size_t wanted = bytes + alignment;  // room for the worst padding
    const bool regular = wanted <= nextSize_;
    const std::size_t size = regular ? nextSize_ : roundUp(wanted, BlockSource::kAlignment);
    chunks_.reserve(chunks_.size() + 1);           // may throw: nothing has changed yet
    std::byte* block = BlockSource::take(size);    // likewise
    chunks_.push_back(ArenaChunk{block, size, 0});  // cannot throw: reserved
    if (regular) nextSize_ *= 2;  // only after a block of nextSize_ was given: no source gives one near 2^63
    chunk = chunks_.size() - 1;
    from = 0;
    need = fit(block, size, 0, bytes, alignment);
  }
  if (chunk != current_) {  // commit the move: the chunks passed keep what they held
    chunks_[current_].filled = used_;
    before_ += used_;
    current_ = chunk;
  }
  void* p = chunks_[current_].bytes + from + (need - bytes);
  used_ = from + need;
  ++allocations_;
  highWater_ = std::max(highWater_, inUse());
  return p;
}

void Arena::do_deallocate(void* p, std::size_t bytes, std::size_t alignment) noexcept {
  static_cast<void>(alignment);
#if defined(DRIFT_MEMORY_CHECKS)
  // nothing is given back here, but memory a rewind, reset or trim already gave back is a container that outlived
  // them: find p's chunk and check it is below where the arena stands
  const auto at = reinterpret_cast<std::uintptr_t>(p);
  bool live = false;
  for (std::size_t k = 0; k < chunks_.size() && !live; ++k) {
    const auto base = reinterpret_cast<std::uintptr_t>(chunks_[k].bytes);
    if (at < base || at > base + chunks_[k].size) continue;
    const std::size_t end = static_cast<std::size_t>(at - base) + bytes;
    const std::size_t standing = k < current_ ? chunks_[k].filled : k == current_ ? used_ : 0;
    live = end <= standing;
  }
  DRIFT_MEMORY_EXPECT(live, "Arena::deallocate", "memory a rewind, reset or trim already gave back");
#else
  static_cast<void>(p);
  static_cast<void>(bytes);
#endif
}

void Arena::rewind(ArenaMark mark) noexcept {
  const bool behind = mark.chunk < current_ || (mark.chunk == current_ && mark.used <= used_);
  static_cast<void>(behind);  // read only by the check
  DRIFT_MEMORY_EXPECT(behind, "Arena::rewind", "a mark ahead of where the arena stands");
  for (std::size_t k = mark.chunk; k < current_; ++k) {
    before_ -= chunks_[k].filled;
    chunks_[k].filled = 0;
  }
  current_ = mark.chunk;
  used_ = mark.used;
}

void Arena::trim() noexcept {
  DRIFT_MEMORY_EXPECT(inUse() == 0, "Arena::trim", "a trim while memory is in use");
  for (std::size_t k = 1; k < chunks_.size(); ++k) BlockSource::give(chunks_[k].bytes, chunks_[k].size);
  chunks_.resize(1);
  current_ = 0;
  nextSize_ = chunks_[0].size * 2;
}

}  // namespace memory
}  // namespace core
}  // namespace drift
