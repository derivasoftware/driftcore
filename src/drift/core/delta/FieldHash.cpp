#include "drift/core/delta/FieldHash.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace drift {
namespace core {
namespace delta {

std::uint64_t FieldHash::fnv(std::uint64_t hash, const void* bytes, std::size_t size) noexcept {
  const auto* p = static_cast<const unsigned char*>(bytes);
  for (std::size_t i = 0; i < size; ++i) {
    hash ^= p[i];
    hash *= 0x100000001b3ULL;
  }
  return hash;
}

std::uint64_t FieldHash::finish(std::uint64_t x) noexcept {
  x ^= x >> 30;
  x *= 0xbf58476d1ce4e5b9ULL;
  x ^= x >> 27;
  x *= 0x94d049bb133111ebULL;
  x ^= x >> 31;
  return x;
}

std::uint64_t FieldHash::text(std::string_view text) noexcept {
  unsigned char length[8];
  std::uint64_t n = text.size();
  for (unsigned char& byte : length) byte = static_cast<unsigned char>(n), n >>= 8;  // little-endian on every platform
  return finish(fnv(fnv(0xcbf29ce484222325ULL, length, sizeof length), text.data(), text.size()));
}

std::uint64_t FieldHash::mix(std::uint64_t a, std::uint64_t b) noexcept {
  return finish(a ^ (b + 0x9e3779b97f4a7c15ULL + (a << 6) + (a >> 2)));
}

std::uint64_t FieldHash::of(const drift::core::facts::FactBase& facts, std::uint32_t entity, FieldClasses classes) {
  std::vector<std::pair<std::string_view, std::string_view>> fields;
  for (const auto& [field, value] : facts.values(entity))
    if (classes.has(facts.classOf(field))) fields.emplace_back(facts.fieldName(field), value);
  std::sort(fields.begin(), fields.end());
  std::uint64_t hash = text(facts.kindName(facts.kindOf(entity)));
  for (const auto& [name, value] : fields) hash = mix(mix(hash, text(name)), text(value));
  return hash;
}

}  // namespace delta
}  // namespace core
}  // namespace drift
