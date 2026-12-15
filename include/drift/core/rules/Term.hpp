#ifndef DRIFTCORE_RULES_TERM_HPP
#define DRIFTCORE_RULES_TERM_HPP

#include <string>

#include "drift/core/rules/TermKind.hpp"

namespace drift {
namespace core {
namespace rules {

/// One term of a literal: a variable (a bare name), an entity (a qualified name) or a value (a number or a string), as
/// written.
struct Term {
  std::string text;
  TermKind kind = TermKind::Entity;
  std::string field = {};     ///< the field read of what the variable is bound to (`r.status`); "" for the entity itself
  std::string property = {};  ///< what the entity bound is, read as a function: name, id or kind (DS-403); "" for none
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_TERM_HPP
