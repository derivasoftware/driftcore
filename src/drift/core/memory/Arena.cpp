#include "drift/core/memory/Arena.hpp"

#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace drift {
namespace core {
namespace memory {

Arena::Arena(std::size_t estimate) {
  const std::size_t size = std::max<std::size_t>(estimate, 256);
  chunks_.push_back(ArenaChunk{std::unique_ptr<std::byte[]>(new std::byte[size]), size});
}

void* Arena::do_allocate(std::size_t bytes, std::size_t alignment) {
  for (;;) {
    ArenaChunk& chunk = chunks_[current_];
    const auto base = reinterpret_cast<std::uintptr_t>(chunk.bytes.get());
    const std::uintptr_t start = (base + used_ + alignment - 1) / alignment * alignment;
    if (start + bytes <= base + chunk.size) {
      used_ = start + bytes - base;
      ++allocations_;
      highWater_ = std::max(highWater_, inUse());
      return reinterpret_cast<void*>(start);
    }
    if (current_ + 1 < chunks_.size() && chunks_[current_ + 1].size >= bytes + alignment) {
      ++current_;  // a chunk kept from an earlier run (reset, not free)
      used_ = 0;
      continue;
    }
    const std::size_t size = std::max(chunks_.front().size, bytes + alignment);
    chunks_.insert(chunks_.begin() + static_cast<std::ptrdiff_t>(current_ + 1),
                   ArenaChunk{std::unique_ptr<std::byte[]>(new std::byte[size]), size});
    ++current_;
    used_ = 0;
  }
}

void Arena::rewind(ArenaMark mark) {
  if (mark.chunk > current_ || (mark.chunk == current_ && mark.used > used_))
    throw std::logic_error("an Arena rewinds to a mark it has passed, not one ahead of it");
  current_ = mark.chunk;
  used_ = mark.used;
}

void Arena::do_deallocate(void* p, std::size_t bytes, std::size_t alignment) {
  static_cast<void>(p);  // one allocation is never given back alone: rewind and reset give back whole runs
  static_cast<void>(bytes);
  static_cast<void>(alignment);
}

void Arena::trim() {
  if (current_ != 0) throw std::logic_error("an Arena trims after a reset, with only its first chunk in use");
  chunks_.resize(1);
}

std::size_t Arena::inUse() const {
  std::size_t total = used_;
  for (std::size_t i = 0; i < current_; ++i) total += chunks_[i].size;  // the earlier chunks count whole
  return total;
}

}  // namespace memory
}  // namespace core
}  // namespace drift
