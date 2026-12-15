#ifndef DRIFTCORE_DELTA_FIELDCLASSES_HPP
#define DRIFTCORE_DELTA_FIELDCLASSES_HPP

#include <cstdint>

#include "drift/core/facts/FieldClass.hpp"

namespace drift {
namespace core {
namespace delta {

/// A set of field classes (DS-1036): which of an entity's fields a hash reads. The delta reads every class but
/// Cosmetic and Restated for an entity's content and Cosmetic alone for where it is written; the ladder reads Semantic
/// alone.
class FieldClasses {
 public:
  /// Every class.
  static constexpr FieldClasses all() noexcept {
    return FieldClasses()
        .with(drift::core::facts::FieldClass::Semantic)
        .with(drift::core::facts::FieldClass::Prose)
        .with(drift::core::facts::FieldClass::Cosmetic)
        .with(drift::core::facts::FieldClass::Derived)
        .with(drift::core::facts::FieldClass::Restated);
  }
  /// Semantic alone: what an entity is, not how it is told.
  static constexpr FieldClasses semantic() noexcept { return FieldClasses().with(drift::core::facts::FieldClass::Semantic); }
  /// Every class but Cosmetic and Restated: what changes an entity, not where it is written nor another field told
  /// again (DS-1206).
  static constexpr FieldClasses content() noexcept {
    return all().without(drift::core::facts::FieldClass::Cosmetic).without(drift::core::facts::FieldClass::Restated);
  }
  /// Cosmetic alone: where it is written.
  static constexpr FieldClasses cosmetic() noexcept { return FieldClasses().with(drift::core::facts::FieldClass::Cosmetic); }
  /// No class.
  constexpr FieldClasses() noexcept = default;
  constexpr FieldClasses with(drift::core::facts::FieldClass c) const noexcept { return FieldClasses(bits_ | bit(c)); }
  constexpr FieldClasses without(drift::core::facts::FieldClass c) const noexcept { return FieldClasses(bits_ & ~bit(c)); }
  constexpr bool has(drift::core::facts::FieldClass c) const noexcept { return (bits_ & bit(c)) != 0; }
  constexpr bool operator==(FieldClasses other) const noexcept { return bits_ == other.bits_; }
  constexpr bool operator!=(FieldClasses other) const noexcept { return bits_ != other.bits_; }

 private:
  constexpr explicit FieldClasses(std::uint8_t bits) noexcept : bits_(bits) {}
  static constexpr std::uint8_t bit(drift::core::facts::FieldClass c) noexcept { return static_cast<std::uint8_t>(1u << static_cast<unsigned>(c)); }
  std::uint8_t bits_ = 0;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_FIELDCLASSES_HPP
