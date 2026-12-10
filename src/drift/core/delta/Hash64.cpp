#include "drift/core/delta/Hash64.hpp"

namespace drift {
namespace core {
namespace delta {

namespace {
constexpr std::uint64_t kPrime = 0x100000001b3ull;
}  // namespace

std::uint64_t Hash64::number(std::uint64_t h, std::uint64_t value) noexcept {
  for (int i = 0; i < 8; ++i) {
    h ^= (value >> (8 * i)) & 0xffu;
    h *= kPrime;
  }
  return h;
}

std::uint64_t Hash64::text(std::uint64_t h, std::string_view bytes) noexcept {
  h = number(h, bytes.size());
  for (unsigned char c : bytes) {
    h ^= c;
    h *= kPrime;
  }
  return h;
}

std::uint64_t Hash64::finish(std::uint64_t h) noexcept {
  h ^= h >> 30;
  h *= 0xbf58476d1ce4e5b9ull;
  h ^= h >> 27;
  h *= 0x94d049bb133111ebull;
  h ^= h >> 31;
  return h;
}

}  // namespace delta
}  // namespace core
}  // namespace drift
