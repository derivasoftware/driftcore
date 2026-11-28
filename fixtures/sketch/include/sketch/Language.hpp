#ifndef SKETCH_LANGUAGE_HPP
#define SKETCH_LANGUAGE_HPP

#include <memory>

#include "drift/core/parse/Language.hpp"
#include "sketch/Field.hpp"

namespace sketch {

/// sketch, the language of driftcore's own tests (DS-646), as the core reads it: its grammar, ".sk", the names of
/// its grammar's fields in the order of sketch::Field, and where a syntax error sits in its words.
std::shared_ptr<const drift::core::parse::Language> language();

/// The name grammar.js gives `field`: "name", "base".
const char* nameOf(Field field);

}  // namespace sketch

#endif  // SKETCH_LANGUAGE_HPP
