#ifndef DRIFTCORE_RULES_FORMULA_HPP
#define DRIFTCORE_RULES_FORMULA_HPP

#include <string>
#include <vector>

#include "drift/core/rules/FormulaOf.hpp"
#include "drift/core/rules/Literal.hpp"
#include "drift/core/rules/Range.hpp"
#include "drift/core/rules/TableColumn.hpp"
#include "drift/core/rules/WrittenClause.hpp"

namespace drift {
namespace core {
namespace rules {

/// What a rule, a definition or a table says, read from its syntax and never from prose.
struct Formula {
  std::vector<Range> ranges;                 ///< a rule's for
  std::vector<Literal> where;                ///< a rule's where; a table's, with those its columns say (REQ-00754-1)
  std::vector<Literal> filter;               ///< a table's where without those its columns say: what filters its rows
  std::vector<std::vector<Literal>> claims;  ///< a rule's holds or never lines (one is expected)
  bool never = false;                        ///< the claim is a never
  std::vector<std::string> parameters;       ///< a definition's parameters
  std::vector<std::vector<Literal>> cases;   ///< a definition's if lines
  std::vector<TableColumn> columns;               ///< a table's columns
  /// every clause line, in the order written: one per text the fields join with "; " under its key (DS-1019)
  std::vector<WrittenClause> written;
  FormulaOf of = FormulaOf::Rule;  ///< a rule's, a definition's or a table's (DS-1201)
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_FORMULA_HPP
