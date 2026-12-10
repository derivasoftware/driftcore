#ifndef DRIFTCORE_DELTA_SNAPSHOT_HPP
#define DRIFTCORE_DELTA_SNAPSHOT_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "drift/core/facts/FactBase.hpp"
#include "drift/core/memory/Strings.hpp"

namespace drift {
namespace core {
namespace delta {

class Patch;

/// A version of a model as ids into a timeline's names (DS-1039): its words, its entities in order with their fields
/// in order, its relations and findings, and its frame. A patch moves it forward with no text hashed, and it is
/// written as a fact base once, at the end, so a version many steps away costs one fact base, not one per step.
class Snapshot {
 public:

  /// A version holding nothing, where a timeline starts.
  Snapshot() = default;
  /// A sealed version read as ids into out_names, its texts interned there; a base not sealed is
  /// std::invalid_argument.
  static Snapshot of(const drift::core::facts::FactBase& facts, drift::core::memory::Strings& out_names);
  /// The version the patch moves this one to; a patch not taken from this version is std::invalid_argument.
  void advance(const Patch& patch);
  /// Writes it into out_facts, empty, and seals it; one already written to is std::invalid_argument.
  void write(const drift::core::memory::Strings& names, drift::core::facts::FactBase& out_facts) const;
  std::uint32_t entities() const noexcept { return static_cast<std::uint32_t>(key_.size()); }
  /// What it holds, in bytes.
  std::size_t bytes() const noexcept;

 private:
  using Relation = std::array<std::uint32_t, 4>;  // kind, from, to, qualifier
  using Finding = std::vector<std::uint32_t>;     // code, severity, subject, message, place, bound keys

  static std::uint32_t idOf(drift::core::memory::Strings& out_names, std::string_view text, bool emptyIsNone);
  static std::string_view textOf(const drift::core::memory::Strings& names, std::uint32_t id);  ///< "" for none()
  void advanceEntities(const Patch& patch);
  void advanceRelations(const Patch& patch);
  void advanceFindings(const Patch& patch);

  std::vector<std::uint32_t> kindWord_;
  std::vector<std::uint8_t> kindShape_;  // perspective << 4 | containment
  std::vector<std::uint32_t> relationWord_;
  std::vector<std::uint8_t> relationDerived_;
  std::vector<std::uint32_t> fieldKind_;
  std::vector<std::uint32_t> fieldWord_;
  std::vector<std::uint8_t> fieldClass_;
  std::vector<std::uint32_t> key_;
  std::vector<std::uint32_t> kind_;
  std::vector<std::uint32_t> parent_;
  std::vector<std::uint32_t> valueEnd_;  // entity i's values end here
  std::vector<std::uint32_t> valueField_;
  std::vector<std::uint32_t> valueText_;
  std::vector<Relation> relation_;
  std::vector<Finding> finding_;
  std::vector<std::uint32_t> frame_;  // tool, engine, revision, roots; empty for the empty frame
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_SNAPSHOT_HPP
