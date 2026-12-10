#ifndef DRIFT_CORE_MEMORY_BLOCKSOURCE_HPP
#define DRIFT_CORE_MEMORY_BLOCKSOURCE_HPP

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace drift {
namespace core {
namespace memory {

/// Every block of the memory module is aligned to one cache line (D3); a Region holds values aligned up to it.
constexpr std::size_t kBlockAlignment = 64;

/// The limit of one kind of the memory module, in its own unit.
enum class Reach : std::uint8_t {
  RegionBytes,   ///< a Region's bytes: 4 GiB - 1, 0xFFFFFFFF being Offset's no place
  ColumnRows,    ///< a Column's rows: 2^32 - 1
  StringsNames,  ///< a Strings' names: 2^30, so its table stays under three quarters full
  StringsBytes,  ///< a Strings' bytes of text: 4 GiB - 1
  CsrNodes,      ///< a Csr's nodes: 2^32 - 2, so nodes + 1 offsets fit a Column
  BitsetIds,     ///< a Bitset's ids: 2^32 - 1
};

/// Where every block of the memory module comes from: zero-filled, aligned to 64 bytes (one cache line, D3), and
/// given back to it. It knows each kind's limit. In DRIFT_MEMORY_TESTING builds it carries the tests' seam (w2:pS):
/// fail the nth take, lower a limit, force Strings' hash, count the takes. The seam is for single-threaded tests: a
/// TSan build runs without it. Not for: anything outside the module.
class BlockSource {
 public:
  static constexpr std::size_t kAlignment = kBlockAlignment;

  /// a zero-filled block of `bytes` (more than zero), aligned to kAlignment; std::bad_alloc when there is none
  static std::byte* take(std::size_t bytes);
  /// gives back a block take() made, of the size asked; a null block is nothing to give
  static void give(std::byte* block, std::size_t bytes) noexcept;
  /// the limit of a kind; inline, as every row a column takes asks it (DS-1056)
  static std::size_t reach(Reach kind) noexcept {
#ifdef DRIFT_MEMORY_TESTING
    return reach_[static_cast<std::size_t>(kind)];
#else
    return kDefaultReach[static_cast<std::size_t>(kind)];
#endif
  }
  /// Strings' hash of a text: the computed one, or the forced one in a testing build
  static std::uint32_t hashed(std::uint32_t computed) noexcept;

  // the seam: declared in every build, acting only in DRIFT_MEMORY_TESTING builds
  static void failAt(std::size_t nth) noexcept;  ///< the nth take from now throws std::bad_alloc; 0 = never
  /// a kind's limit, by the name a LimitExceeded carries ("Region", "Column", "Strings names", "Strings bytes", "Csr",
  /// "Bitset"); another name is a misuse
  static void lowerReach(std::string_view type, std::size_t limit) noexcept;
  static void forceHash(std::uint32_t hash) noexcept;  ///< every Strings text hashes to `hash`
  static std::size_t taken() noexcept;                 ///< the takes so far
  /// every block taken from now on starts `offset` bytes past a kPlacement boundary (a multiple of kAlignment, under
  /// kPlacement), so a test fixes where a block falls against a large alignment instead of taking the heap's word
  static void placeAt(std::size_t offset) noexcept;
  static void restore() noexcept;  ///< no failure, every limit, the hash and the placement as they are by default

 private:
  static constexpr std::size_t kKinds = 6;
  static constexpr std::size_t kPlacement = 4096;  ///< testing builds take every block on this boundary, plus placement_
  static constexpr std::size_t kDefaultReach[kKinds] = {
      0xFFFFFFFFu,            // RegionBytes
      0xFFFFFFFFu,            // ColumnRows
      std::size_t{1} << 30,   // StringsNames
      0xFFFFFFFFu,            // StringsBytes
      0xFFFFFFFEu,            // CsrNodes
      0xFFFFFFFFu,            // BitsetIds
  };
  static constexpr std::string_view kName[kKinds] = {"Region", "Column", "Strings names", "Strings bytes", "Csr",
                                                     "Bitset"};
  // the seam's settings, used only in DRIFT_MEMORY_TESTING builds (single-threaded tests: no TSan with it)
  static std::size_t failAt_;
  static std::size_t taken_;
  static std::size_t reach_[kKinds];
  static bool hashForced_;
  static std::uint32_t hash_;
  static std::size_t placement_;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_BLOCKSOURCE_HPP
