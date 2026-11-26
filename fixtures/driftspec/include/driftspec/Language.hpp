#ifndef DRIFTSPEC_LANGUAGE_HPP
#define DRIFTSPEC_LANGUAGE_HPP

#include <memory>

#include "ds/parse/Field.hpp"
#include "drift/core/parse/Language.hpp"

namespace driftspec {

/// DriftSpec as a language the core reads: its grammar, ".ds", the names of its grammar's fields in the order
/// of ds::parse::Field, and where a syntax error sits in its words (DS-523). The language's half of the parser seam (driftcore).
std::shared_ptr<const drift::core::parse::Language> language();

/// The name grammar.js gives `field`: "name", "else_scenario".
const char* nameOf(ds::parse::Field field);

}  // namespace driftspec

#endif  // DRIFTSPEC_LANGUAGE_HPP
