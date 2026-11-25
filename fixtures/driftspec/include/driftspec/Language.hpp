#ifndef DRIFTSPEC_LANGUAGE_HPP
#define DRIFTSPEC_LANGUAGE_HPP

#include <memory>

#include "ds/parse/Field.hpp"
#include "ds/parse/Language.hpp"

namespace driftspec {

/// DriftSpec as a language the core reads: its grammar, ".ds", and the names of its grammar's fields in the order
/// of ds::parse::Field. The language's half of the parser seam (driftcore).
std::shared_ptr<const ds::parse::Language> language();

/// The name grammar.js gives `field`: "name", "else_scenario".
const char* nameOf(ds::parse::Field field);

}  // namespace driftspec

#endif  // DRIFTSPEC_LANGUAGE_HPP
