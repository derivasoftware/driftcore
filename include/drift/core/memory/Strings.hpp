#ifndef DRIFT_CORE_MEMORY_STRINGS_HPP
#define DRIFT_CORE_MEMORY_STRINGS_HPP

#include <cstdint>
#include <utility>
#include <string_view>

#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Misuse.hpp"

namespace drift {
namespace core {
namespace memory {

/// Interned names as plain data: every distinct text once in one blob, with its offset, length and hash in columns, and
/// an open-addressing table of uint32 slots kept under three quarters full. A NameId is a row, given in the order the
/// texts arrive (never by the hash), so the same texts give the same ids on every platform. An intern or absorb that
/// throws leaves every name as it was. Not for: texts that change; ids that must survive a reset.
class Strings {
 public:
  using NameId = std::uint32_t;
  static constexpr NameId none() noexcept { return 0xFFFFFFFFu; }

  explicit Strings(std::size_t estimateNames = 0, std::size_t estimateBytes = 0);
  Strings(const Strings&) = default;
  Strings(Strings&&) noexcept = default;
  /// Copy and swap: the copy is made whole first, so a block that fails leaves this table as it was (CST-00050-1).
  Strings& operator=(const Strings& other) {
    Strings copy(other);
    *this = std::move(copy);
    return *this;
  }
  Strings& operator=(Strings&&) noexcept = default;

  NameId intern(std::string_view text);     ///< its id, adding it when new; text may be a view of one it holds
  NameId find(std::string_view text) const noexcept;  ///< its id, or none()
  /// the exact bytes of an id; valid until the next intern, absorb or reset
  std::string_view view(NameId id) const noexcept {
    Misuse::expect(id < size(), "Strings::view", "an id past the size");
    return std::string_view(blob_.data() + offset_[id], length_[id]);
  }
  /// interns other's texts in other's id order; answer[i] is the id here of other's id i
  Column<NameId> absorb(const Strings& other);

  std::uint32_t size() const noexcept { return offset_.size(); }
  void reset() noexcept;  ///< no names, every block and the table's size kept
  std::size_t blobBytes() const noexcept { return blob_.size(); }
  std::size_t slotCount() const noexcept { return slots_.size(); }

 private:
  static constexpr std::uint32_t kMinimumSlots = 64;
  static std::uint64_t mix(std::uint64_t h) noexcept;
  static std::uint32_t hash(std::string_view text) noexcept;
  static std::uint32_t slotsFor(std::size_t names) noexcept;
  std::uint32_t slotOf(std::string_view text, std::uint32_t h) const noexcept;
  void rehash(std::uint32_t slots);
  void roomFor(std::size_t names, std::size_t bytes);  ///< every column and the table, before a write

  Column<char> blob_;
  Column<std::uint32_t> offset_;
  Column<std::uint32_t> length_;
  Column<std::uint32_t> hash_;
  Column<std::uint32_t> slots_;
};

}  // namespace memory
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_MEMORY_STRINGS_HPP
