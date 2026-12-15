#ifndef DRIFTCORE_RULES_LITERALFORM_HPP
#define DRIFTCORE_RULES_LITERALFORM_HPP

namespace drift {
namespace core {
namespace rules {

/// How a literal reads (DS-94): a relation, a kind, containment, a comparison, a definition applied or the literal
/// argument a call passes; a value that matches a pattern, and a member's flag (DS-403); a value among the names a list
/// field holds, has(x.f, v) (DS-1142).
enum class LiteralForm { Relation, Kind, In, Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual, Call, Arg, Matches, Flag, Has };

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_LITERALFORM_HPP
