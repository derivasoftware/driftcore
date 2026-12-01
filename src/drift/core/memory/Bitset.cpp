#include "drift/core/memory/Bitset.hpp"

#include <cstring>

#include "drift/core/memory/LimitExceeded.hpp"

namespace drift {
namespace core {
namespace memory {

Bitset::Bitset(std::uint32_t bits) { resize(bits); }

Bitset::Bitset(Bitset&& other) noexcept : words_(std::move(other.words_)), bits_(std::exchange(other.bits_, 0)) {}

Bitset& Bitset::operator=(Bitset&& other) noexcept {
  changed();
  words_ = std::move(other.words_);
  bits_ = std::exchange(other.bits_, 0);
  return *this;
}

void Bitset::resize(std::uint32_t bits) {
  const std::size_t limit = BlockSource::reach(Reach::BitsetIds);
  if (bits > limit) throw LimitExceeded("Bitset", limit, bits);
  const std::size_t words = (static_cast<std::size_t>(bits) + 63) / 64;  // in size_t: no wrap at 2^32 - 1
  words_.reserve(words);  // may throw: the set is as it was
  changed();
  words_.reset();
  words_.append(words, 0);  // within the reserve: cannot throw
  bits_ = bits;
}

std::uint32_t Bitset::count() const noexcept {
  std::uint32_t n = 0;
  const std::uint64_t* w = words_.data();
  for (std::uint32_t i = 0; i < words_.size(); ++i) n += static_cast<std::uint32_t>(__builtin_popcountll(w[i]));
  return n;
}

void Bitset::unite(const Bitset& other) noexcept {
  sameSize(other, "Bitset::unite");
  changed();
  std::uint64_t* w = words_.data();
  const std::uint64_t* o = other.words_.data();
  for (std::uint32_t i = 0; i < words_.size(); ++i) w[i] |= o[i];
}

void Bitset::intersect(const Bitset& other) noexcept {
  sameSize(other, "Bitset::intersect");
  changed();
  std::uint64_t* w = words_.data();
  const std::uint64_t* o = other.words_.data();
  for (std::uint32_t i = 0; i < words_.size(); ++i) w[i] &= o[i];
}

void Bitset::subtract(const Bitset& other) noexcept {
  sameSize(other, "Bitset::subtract");
  changed();
  std::uint64_t* w = words_.data();
  const std::uint64_t* o = other.words_.data();
  for (std::uint32_t i = 0; i < words_.size(); ++i) w[i] &= ~o[i];  // read before written: other may be this
}

bool Bitset::operator==(const Bitset& other) const noexcept {
  return bits_ == other.bits_ &&
         (words_.size() == 0 || std::memcmp(words_.data(), other.words_.data(), words_.size() * 8) == 0);
}

}  // namespace memory
}  // namespace core
}  // namespace drift
