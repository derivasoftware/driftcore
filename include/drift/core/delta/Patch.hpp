#ifndef DRIFTCORE_DELTA_PATCH_HPP
#define DRIFTCORE_DELTA_PATCH_HPP

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "drift/core/facts/FactBase.hpp"
#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Strings.hpp"

namespace drift {
namespace core {
namespace delta {

/// What one version of a model writes that the one before did not, with its text (DS-1039): the words when they
/// changed, the keys only the earlier holds, every entity the later writes otherwise than the earlier (its kind,
/// parent, fields in order and the key written just before it), the relations and findings added and removed as
/// counted multisets, and the frame when it changed. Every text is an id into names a timeline holds once, so a patch
/// is columns of ids. Applied to the earlier version it writes the later one: the same words, entities in the same
/// order with the same fields in the same order, the same relations and findings counted alike and the same frame.
class Patch {
 public:
  static constexpr std::uint32_t none() noexcept { return drift::core::memory::Strings::none(); }

  /// The patch from one sealed version to the next, its texts interned in out_names. A base not sealed is
  /// std::invalid_argument.
  static Patch of(const drift::core::facts::FactBase& before, const drift::core::facts::FactBase& after, drift::core::memory::Strings& out_names);
  /// Writes into out_next, empty, the version this patch moves base to, and seals it. base must be the version the
  /// patch was taken from and names those it was taken with; a base not sealed, one the patch was not taken from or an
  /// out_next written to is std::invalid_argument.
  void apply(const drift::core::facts::FactBase& base, const drift::core::memory::Strings& names, drift::core::facts::FactBase& out_next) const;

  /// Whether it moves nothing: no word, key, entity, relation or finding, and a frame alike but for its revision.
  bool empty() const noexcept;
  /// What its columns hold, in bytes.
  std::size_t bytes() const noexcept;
  /// The same patch in columns no larger than what they hold.
  Patch fitted() const { return *this; }

  bool wordsChanged() const noexcept { return wordsChanged_; }
  /// The words it declares when they changed: a field's kind name, name and class, as ids and its class.
  std::uint32_t fieldWords() const noexcept { return fieldWord_.size(); }
  std::uint32_t fieldWordKind(std::uint32_t i) const { return fieldKind_[i]; }
  std::uint32_t fieldWord(std::uint32_t i) const { return fieldWord_[i]; }
  drift::core::facts::FieldClass fieldWordClass(std::uint32_t i) const {
    return static_cast<drift::core::facts::FieldClass>(fieldClass_[i]);
  }
  /// The entities it writes, in the later version's order: key, kind name and parent key as ids (none at the top); an
  /// entry not whole keeps the earlier kind and parent, and gives none() for them.
  std::uint32_t written() const noexcept { return key_.size(); }
  std::uint32_t writtenKey(std::uint32_t i) const { return key_[i]; }
  std::uint32_t writtenKind(std::uint32_t i) const;
  std::uint32_t writtenParent(std::uint32_t i) const;
  /// Whether it holds every field of the entity it writes; otherwise the entity keeps its kind, parent and field names
  /// in order and it holds only the fields whose text changed, by position.
  bool writtenWhole(std::uint32_t i) const noexcept { return rankOf(whole_, i) != none(); }
  /// Whether the key written just before it is another than in the earlier version, and which: out_key, none() at
  /// the top. An entry that keeps it holds none.
  bool writtenBefore(std::uint32_t i, std::uint32_t& out_key) const noexcept;
  /// What it holds of an entity's fields: (field name, text) ids in the later version's order when whole, else
  /// (position, text) ids of the fields whose text changed.
  std::vector<std::pair<std::uint32_t, std::uint32_t>> writtenValues(std::uint32_t i) const;
  /// The entity's fields as (field name, text) ids in the later version's order, given them in the earlier one; a
  /// position past them is std::invalid_argument.
  std::vector<std::pair<std::uint32_t, std::uint32_t>> valuesOf(
      std::uint32_t i, const std::vector<std::pair<std::uint32_t, std::uint32_t>>& earlier) const;
  /// The entity it writes of a key, or none(); a walk of what it writes.
  std::uint32_t writtenOf(std::uint32_t key) const noexcept;
  /// Whether the later version holds the key no more.
  bool isRemoved(std::uint32_t key) const noexcept;
  /// The keys only the earlier version holds, as ids in ascending order.
  std::uint32_t removedKeys() const noexcept { return removed_.size(); }
  std::uint32_t removedKey(std::uint32_t i) const { return removed_[i]; }

 private:
  using Record = std::vector<std::uint32_t>;  // a relation's or a finding's texts as ids, to count and order them

  static void words(const drift::core::facts::FactBase& before, const drift::core::facts::FactBase& after, drift::core::memory::Strings& out_names, Patch& out_patch);
  static void entities(const drift::core::facts::FactBase& before, const drift::core::facts::FactBase& after, drift::core::memory::Strings& out_names, Patch& out_patch);
  static void relations(const drift::core::facts::FactBase& before, const drift::core::facts::FactBase& after, drift::core::memory::Strings& out_names, Patch& out_patch);
  static void findings(const drift::core::facts::FactBase& before, const drift::core::facts::FactBase& after, drift::core::memory::Strings& out_names, Patch& out_patch);
  static void frames(const drift::core::facts::FactBase& before, const drift::core::facts::FactBase& after, drift::core::memory::Strings& out_names, Patch& out_patch);
  /// Whether an entity is written alike in both: kind, parent, its fields in order and the key written before it.
  static bool same(const drift::core::facts::FactBase& before, std::uint32_t b, const drift::core::facts::FactBase& after, std::uint32_t a);
  static std::uint32_t idOf(drift::core::memory::Strings& out_names, std::string_view text);  ///< none() for ""
  /// Where i stands among the ascending entries of a sparse column; none() when it is not one.
  static std::uint32_t rankOf(const drift::core::memory::Column<std::uint32_t>& entries, std::uint32_t i) noexcept;
  static std::vector<Record> relationRecords(const drift::core::facts::FactBase& facts, drift::core::memory::Strings& out_names);
  static std::vector<Record> findingRecords(const drift::core::facts::FactBase& facts, drift::core::memory::Strings& out_names);
  /// The records only one side holds, each as many times as that side holds it more: out_gone and out_come.
  static void counted(std::vector<Record> before, std::vector<Record> after, std::vector<Record>& out_gone,
                      std::vector<Record>& out_come);

  friend class Snapshot;  // moves a version forward by these columns

  bool wordsChanged_ = false;
  drift::core::memory::Column<std::uint32_t> kindWord_;        // kinds: name
  drift::core::memory::Column<std::uint8_t> kindShape_;        // perspective << 4 | containment
  drift::core::memory::Column<std::uint32_t> relationWord_;    // relation kinds: name
  drift::core::memory::Column<std::uint8_t> relationDerived_;
  drift::core::memory::Column<std::uint32_t> fieldKind_;       // fields: their kind's name, name, class
  drift::core::memory::Column<std::uint32_t> fieldWord_;
  drift::core::memory::Column<std::uint8_t> fieldClass_;
  drift::core::memory::Column<std::uint32_t> removed_;         // keys only the earlier holds, by id
  drift::core::memory::Column<std::uint32_t> key_;             // entities written, in the later's order
  drift::core::memory::Column<std::uint32_t> kind_;            // by whole_'s row
  drift::core::memory::Column<std::uint32_t> parent_;
  drift::core::memory::Column<std::uint32_t> movedAt_;         // entries whose key before changed, ascending
  drift::core::memory::Column<std::uint32_t> before_;          // that key, or none() at the top, by movedAt_'s row
  drift::core::memory::Column<std::uint32_t> whole_;           // entries holding every field, ascending; the rest
                                                               // hold only the fields changed, by position
  drift::core::memory::Column<std::uint32_t> valueEnd_;        // entity i's values end here
  drift::core::memory::Column<std::uint32_t> valueField_;      // field name (or position), text
  drift::core::memory::Column<std::uint32_t> valueText_;
  drift::core::memory::Column<std::uint32_t> relation_;        // 5 per relation: sign, kind, from, to, qualifier
  drift::core::memory::Column<std::uint32_t> finding_;         // sign, code, severity, subject, message, place, bound count
  drift::core::memory::Column<std::uint32_t> bound_;           // bound keys, the findings' in order
  bool frameChanged_ = false;                                  // anything of the frame
  bool frameMoved_ = false;                                    // anything but its revision
  drift::core::memory::Column<std::uint32_t> frame_;           // tool, engine, revision, roots
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_PATCH_HPP
