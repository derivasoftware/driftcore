#ifndef DRIFTCORE_DELTA_PRINT_HPP
#define DRIFTCORE_DELTA_PRINT_HPP

#include <array>
#include <cstdint>
#include <string>
#include <tuple>
#include <vector>

#include "drift/core/delta/ModelDelta.hpp"
#include "drift/core/facts/FactBase.hpp"
#include "drift/core/memory/Strings.hpp"

namespace drift {
namespace core {
namespace delta {

/// One version of a model, as little as tells what changed (DS-1036): per entity, its key, kind and parent, a hash of
/// its content (every field class but Cosmetic, with its kind and parent) and one of where it is written (Cosmetic),
/// and a hash per content field; relations and findings as counted multisets, a finding without its place. It is taken
/// once from a sealed fact base, holds its own texts, and outlives the base; two prints give the delta between them.
class Print {
 public:
  using NameId = drift::core::memory::Strings::NameId;
  /// Throw std::invalid_argument: a base not sealed.
  explicit Print(const drift::core::facts::FactBase& facts);
  /// What changed from `before` to `after`. Their texts are put into one id space (Strings::absorb), so the two compare
  /// by id in one pass; the lists come out in byte order of their keys.
  static ModelDelta diff(const Print& before, const Print& after);
  std::size_t entities() const noexcept { return key_.size(); }
  std::size_t relations() const noexcept { return relation_.size(); }
  std::size_t findings() const noexcept { return finding_.size(); }

 private:
  using Relation = std::tuple<NameId, NameId, NameId, NameId, bool>;  // kind, from, to, qualifier, derived
  using Finding = std::array<NameId, 5>;                               // code, severity, subject, message, bound keys
  static std::vector<std::string> fieldsChanged(const Print& before, std::size_t b, const Print& after, std::size_t a);
  static std::vector<std::string> split(std::string_view joined);

  drift::core::memory::Strings names_;
  std::vector<NameId> key_;
  std::vector<NameId> kind_;
  std::vector<NameId> parent_;
  std::vector<std::uint64_t> content_;   // every class but Cosmetic, with kind and parent
  std::vector<std::uint64_t> cosmetic_;  // where it is written
  std::vector<std::uint32_t> fieldBegin_;  // entity e's content fields are [fieldBegin_[e], fieldBegin_[e + 1])
  std::vector<NameId> fieldName_;          // by name, in byte order
  std::vector<std::uint64_t> fieldHash_;
  std::vector<Relation> relation_;
  std::vector<Finding> finding_;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_PRINT_HPP
