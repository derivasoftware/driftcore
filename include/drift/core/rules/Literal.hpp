#ifndef DRIFTCORE_RULES_LITERAL_HPP
#define DRIFTCORE_RULES_LITERAL_HPP

#include <string>
#include <vector>

#include "drift/core/finding/Location.hpp"
#include "drift/core/rules/LiteralForm.hpp"
#include "drift/core/rules/Term.hpp"

namespace drift {
namespace core {
namespace rules {

/// One literal of a rule, a definition or a table: of a form, over terms, negated when written after `not`.
struct Literal {
  LiteralForm form = LiteralForm::Relation;
  bool negated = false;
  std::string name;  ///< the relation, the kind, the definition or the parameter (arg), as written
  std::vector<Term> terms;
  drift::core::finding::Location location;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_LITERAL_HPP
