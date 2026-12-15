#ifndef DRIFTCORE_RULES_FACTWORDS_HPP
#define DRIFTCORE_RULES_FACTWORDS_HPP

#include <string>

namespace drift {
namespace core {
namespace rules {

/// The words of a tool's facts that the rules' facts read by role, lent by the tool: the core names none of them
/// (DS-1201). DS-1203 has dd generate each domain's words from its .dd. Not IWords: those are the words the engine
/// reads a rule by (its fields, closed values, the warning field); these are the words the facts read a fact base by.
struct FactWords {
  std::string contains;     ///< the relation kind that says what holds what
  std::string captures;     ///< a relation kind a rule reads as contains that holds nothing; "" when the tool has none
  std::string calls;        ///< the relation kind from a call to what it calls
  std::string name;         ///< the field an entity's own name is written in
  std::string flags;        ///< the field an entity's flags are written in, `flagSeparator` between them
  std::string expected;     ///< the field written on an entity named somewhere but declared nowhere
  std::string location;     ///< the field where an entity is written, cosmetic
  std::string param;        ///< the prefix of a parameter's field by its position: its name
  std::string arg;          ///< the prefix of an argument's field by its position: as written
  std::string scopeMarks;   ///< what a written-in scope may end with that is no part of the box's name; trimmed
  char flagSeparator = ',';
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_FACTWORDS_HPP
