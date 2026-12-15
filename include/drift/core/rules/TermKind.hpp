#ifndef DRIFTCORE_RULES_TERMKIND_HPP
#define DRIFTCORE_RULES_TERMKIND_HPP

namespace drift {
namespace core {
namespace rules {

/// What a term of a literal is (DS-347): an entity (a qualified name), a variable (a bare name) or a value (a number or
/// a string), one of the three.
enum class TermKind { Entity, Variable, Value };

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_TERMKIND_HPP
