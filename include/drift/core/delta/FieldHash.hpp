#ifndef DRIFTCORE_DELTA_FIELDHASH_HPP
#define DRIFTCORE_DELTA_FIELDHASH_HPP

#include <cstdint>
#include <string_view>

#include "drift/core/delta/FieldClasses.hpp"
#include "drift/core/facts/FactBase.hpp"

namespace drift {
namespace core {
namespace delta {

/// The one hash of the delta (DS-1036): an entity's fields of the classes asked, and the mix every larger hash (a
/// version's print, the ladder's subtrees) is built with. 64 bits, the same on every platform and every run, so a hash
/// written by one run compares with another's.
class FieldHash {
 public:
  /// The entity's kind and its (field name, text) pairs of those classes, by field name; not its key, so two entities
  /// of one content hash alike wherever they are and whatever they are called, and not the order its fields were
  /// written. Every text is length-prefixed, so no two splittings of one string hash alike. The base must be sealed.
  static std::uint64_t of(const drift::core::facts::FactBase& facts, std::uint32_t entity, FieldClasses classes);
  /// The hash of a text, length-prefixed: FNV-1a 64 over its length's 8 bytes and its bytes, then finished.
  static std::uint64_t text(std::string_view text) noexcept;
  /// Two hashes into one, the order kept: mix(a, b) is not mix(b, a).
  static std::uint64_t mix(std::uint64_t a, std::uint64_t b) noexcept;

 private:
  /// FNV-1a 64 of bytes, from a running hash.
  static std::uint64_t fnv(std::uint64_t hash, const void* bytes, std::size_t size) noexcept;
  /// The splitmix64 finaliser: every bit of the input moves every bit of the output.
  static std::uint64_t finish(std::uint64_t x) noexcept;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_FIELDHASH_HPP
