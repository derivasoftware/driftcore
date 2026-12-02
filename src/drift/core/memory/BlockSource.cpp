#include "drift/core/memory/BlockSource.hpp"

#include <cstdint>
#include <cstring>
#include <new>

#include "drift/core/memory/Misuse.hpp"

namespace drift {
namespace core {
namespace memory {

std::size_t BlockSource::failAt_ = 0;
std::size_t BlockSource::taken_ = 0;
std::size_t BlockSource::reach_[kKinds] = {kDefaultReach[0], kDefaultReach[1], kDefaultReach[2],
                                           kDefaultReach[3], kDefaultReach[4], kDefaultReach[5]};
bool BlockSource::hashForced_ = false;
std::uint32_t BlockSource::hash_ = 0;
std::size_t BlockSource::placement_ = 0;

std::byte* BlockSource::take(std::size_t bytes) {
#ifdef DRIFT_MEMORY_TESTING
  ++taken_;
  if (failAt_ != 0 && --failAt_ == 0) throw std::bad_alloc();
  // a testing build takes the block on a kPlacement boundary and hands it out placement_ bytes past it: where it
  // falls against any alignment up to kPlacement is then the test's choice (give finds the boundary again)
  auto* base = static_cast<std::byte*>(::operator new(placement_ + bytes, std::align_val_t{kPlacement}));
  std::memset(base + placement_, 0, bytes);
  return base + placement_;
#else
  void* block = ::operator new(bytes, std::align_val_t{kAlignment});
  std::memset(block, 0, bytes);
  return static_cast<std::byte*>(block);
#endif
}

void BlockSource::give(std::byte* block, std::size_t bytes) noexcept {
  static_cast<void>(bytes);  // the unsized form: sized deallocation is not on by default in every compiler
  if (block == nullptr) {
    return;
  }
#ifdef DRIFT_MEMORY_TESTING
  ::operator delete(block - reinterpret_cast<std::uintptr_t>(block) % kPlacement, std::align_val_t{kPlacement});
#else
  ::operator delete(block, std::align_val_t{kAlignment});
#endif
}

std::size_t BlockSource::reach(Reach kind) noexcept {
#ifdef DRIFT_MEMORY_TESTING
  return reach_[static_cast<std::size_t>(kind)];
#else
  return kDefaultReach[static_cast<std::size_t>(kind)];
#endif
}

std::uint32_t BlockSource::hashed(std::uint32_t computed) noexcept {
#ifdef DRIFT_MEMORY_TESTING
  if (hashForced_) {
    return hash_;
  }
#endif
  return computed;
}

#ifdef DRIFT_MEMORY_TESTING
void BlockSource::failAt(std::size_t nth) noexcept { failAt_ = nth; }

void BlockSource::lowerReach(std::string_view type, std::size_t limit) noexcept {
  std::size_t k = 0;
  while (k + 1 < kKinds && kName[k] != type) ++k;
  Misuse::expect(kName[k] == type, "BlockSource::lowerReach", "a type with no limit");
  reach_[k] = limit;
}

void BlockSource::forceHash(std::uint32_t hash) noexcept {
  hashForced_ = true;
  hash_ = hash;
}

std::size_t BlockSource::taken() noexcept { return taken_; }

void BlockSource::placeAt(std::size_t offset) noexcept {
  Misuse::expect(offset % kAlignment == 0 && offset < kPlacement, "BlockSource::placeAt",
                 "a placement off the block alignment or past the boundary");
  placement_ = offset;
}

void BlockSource::restore() noexcept {  // the count runs on: a test reads differences
  failAt_ = 0;
  for (std::size_t k = 0; k < kKinds; ++k) reach_[k] = kDefaultReach[k];
  hashForced_ = false;
  hash_ = 0;
  placement_ = 0;
}
#else
// outside a testing build the seam does nothing: no failure, no limit lowered, no hash forced, no count
void BlockSource::failAt(std::size_t) noexcept {}
void BlockSource::lowerReach(std::string_view, std::size_t) noexcept {}
void BlockSource::forceHash(std::uint32_t) noexcept {}
std::size_t BlockSource::taken() noexcept { return 0; }
void BlockSource::placeAt(std::size_t) noexcept {}
void BlockSource::restore() noexcept {}
#endif

}  // namespace memory
}  // namespace core
}  // namespace drift
