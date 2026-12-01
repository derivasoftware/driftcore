#ifndef DRIFT_CORE_MEMORY_BITSET_HPP
#define DRIFT_CORE_MEMORY_BITSET_HPP

#include <cstdint>
#include <utility>

#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Misuse.hpp"

namespace drift {
namespace core {
namespace memory {

/// A dense set over the ids [0, size): one bit each, in 64-bit words of a Column; the bits past the size are always
/// clear. Set algebra is a word at a time and may take the set itself. Not for: a few ids out of millions.
class Bitset {
 public:
  explicit Bitset(std::uint32_t bits = 0);
  Bitset(const Bitset&) = default;
  Bitset& operator=(const Bitset&) = default;
  Bitset(Bitset&& other) noexcept;
  Bitset& operator=(Bitset&& other) noexcept;

  void resize(std::uint32_t bits);  ///< every id clear at the new size; the block kept
  void set(std::uint32_t id) noexcept {
    Misuse::expect(id < bits_, "Bitset::set", "an id past the size");
    changed();
    words_[id >> 6] |= bit(id);
  }
  void clear(std::uint32_t id) noexcept {
    Misuse::expect(id < bits_, "Bitset::clear", "an id past the size");
    changed();
    words_[id >> 6] &= ~bit(id);
  }
  bool test(std::uint32_t id) const noexcept {
    Misuse::expect(id < bits_, "Bitset::test", "an id past the size");
    return (words_[id >> 6] & bit(id)) != 0;
  }
  std::uint32_t count() const noexcept;
  std::uint32_t size() const noexcept { return bits_; }
  std::size_t relocations() const noexcept { return words_.relocations(); }

  void unite(const Bitset& other) noexcept;      ///< this |= other; other may be this
  void intersect(const Bitset& other) noexcept;  ///< this &= other
  void subtract(const Bitset& other) noexcept;   ///< this &= ~other

  /// calls f with each member, lowest id first; f must not change the set (checked builds count the changes)
  template <class F>
  void forEach(F f) const {
    const std::uint64_t before = changes_;
    const std::uint32_t words = words_.size();
    for (std::uint32_t w = 0; w < words; ++w) {
      std::uint64_t word = words_.data()[w];
      while (word != 0) {
        f(w * 64u + lowest(word));
        Misuse::expect(changes_ == before, "Bitset::forEach", "the visit changed the set");
        word &= word - 1;
      }
    }
  }

  bool operator==(const Bitset& other) const noexcept;
  bool operator!=(const Bitset& other) const noexcept { return !(*this == other); }

 private:
  static std::uint64_t bit(std::uint32_t id) noexcept { return std::uint64_t{1} << (id & 63u); }
  /// the index of a word's lowest set bit (word is not zero), and a word's set bits: the compiler's builtins where it
  /// has them, a portable loop elsewhere (w2:pC, #20)
  static std::uint32_t lowest(std::uint64_t word) noexcept {
#ifdef __GNUC__
    return static_cast<std::uint32_t>(__builtin_ctzll(word));
#else
    std::uint32_t n = 0;
    for (; (word & 1u) == 0; word >>= 1) ++n;
    return n;
#endif
  }
  static std::uint32_t ones(std::uint64_t word) noexcept {
#ifdef __GNUC__
    return static_cast<std::uint32_t>(__builtin_popcountll(word));
#else
    std::uint32_t n = 0;
    for (; word != 0; word &= word - 1) ++n;
    return n;
#endif
  }
  void sameSize(const Bitset& other, const char* where) const noexcept {
    Misuse::expect(other.bits_ == bits_, where, "a set of another size");
  }
  void changed() noexcept {
    if constexpr (Misuse::kChecked) ++changes_;  // what forEach compares, in checked builds
  }

  Column<std::uint64_t> words_;
  std::uint32_t bits_ = 0;
  std::uint64_t changes_ = 0;  ///< counted in checked builds only; the class is the same in every build
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_BITSET_HPP
