#ifndef DRIFTCORE_RULES_FORMULAOF_HPP
#define DRIFTCORE_RULES_FORMULAOF_HPP

namespace drift {
namespace core {
namespace rules {

/// What a formula is the formula of (DS-1201): a rule, a definition or a table. The tool's binder says it; the engine
/// reads it, never the tool's kind of the entity.
enum class FormulaOf { Rule, Definition, Table };

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_FORMULAOF_HPP
