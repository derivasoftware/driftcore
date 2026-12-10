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
};

}  // namespace facts
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FACTS_FIELDCLASS_HPP
