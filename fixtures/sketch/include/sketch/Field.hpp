#ifndef SKETCH_FIELD_HPP
#define SKETCH_FIELD_HPP

#include <cstdint>

namespace sketch {

/// A field of the sketch grammar, in the grammar's order (grammar/grammar.js): what a child is to the node that holds
/// it. The core's tree reader turns each into the grammar's field id by the names the language hands.
enum class Field : std::uint8_t { base, key, kind, name, text, value };

}  // namespace sketch

#endif  // SKETCH_FIELD_HPP
