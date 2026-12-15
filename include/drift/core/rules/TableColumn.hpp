#ifndef DRIFTCORE_RULES_TABLECOLUMN_HPP
#define DRIFTCORE_RULES_TABLECOLUMN_HPP

#include <string>
#include <vector>

#include "drift/core/finding/Location.hpp"
#include "drift/core/rules/ColumnForm.hpp"
#include "drift/core/rules/Literal.hpp"

namespace drift {
namespace core {
namespace rules {

/// One column of a table (DS-268): a field of the row, what is related to the row, or a yes/no.
struct TableColumn {
  std::string name;
  ColumnForm form = ColumnForm::Field;
  std::string variable;  ///< the row's variable (field, property) or the one shown (related)
  std::string field;     ///< the field read
  std::string property;  ///< what is read of the entity, as a rule reads it: name, id or kind (DS-437)
  std::vector<Literal> body;
  drift::core::finding::Location location;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_TABLECOLUMN_HPP
