#ifndef DRIFTCORE_FACTS_FIELDCLASS_HPP
#define DRIFTCORE_FACTS_FIELDCLASS_HPP

#include <cstdint>

namespace drift {
namespace core {
namespace facts {

/// What a field is to a reader of a change (DS-1035): its meaning, its words, its place, or computed from the rest.
enum class FieldClass : std::uint8_t {
  Semantic,  ///< a signature, a type, a multiplicity
  Prose,     ///< a title, a note, a text
  Cosmetic,  ///< where it is written, an order of no meaning
  Derived,   ///< computed by the tool from other facts
  /// another field of the entity told again item by item, for a reader of the facts alone (an operation's parameters
  /// one field a position beside their joined text, DS-1206): never a change of its own, so the delta leaves it out of
  /// what changed and of the content it compares, and the ladder reads it no more than any class but Semantic
  Restated,
};

}  // namespace facts
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FACTS_FIELDCLASS_HPP
