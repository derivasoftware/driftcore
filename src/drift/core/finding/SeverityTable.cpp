#include "drift/core/finding/SeverityTable.hpp"

#include <stdexcept>
#include <string>
#include <utility>

namespace drift {
namespace core {
namespace finding {

SeverityTable::SeverityTable(std::vector<SeverityRow> rows) : rows_(std::move(rows)) { check(); }

// DriftSpec's severity table, as Metamodel::buildSeverities writes it (DS-379, DS-386)
SeverityTable SeverityTable::standard() {
  return SeverityTable({
      {"error", true, false, "error"},
      {"warning", false, false, "warning"},
      {"coverage", false, true, "information"},
  });
}

const SeverityRow& SeverityTable::rowOf(SeverityId id) const {
  if (!holds(id))
    throw std::out_of_range("severity " + std::to_string(id.index()) + " is outside a table of " +
                            std::to_string(rows_.size()) + " severities");
  return rows_[id.index()];
}

// a table with no row describes nothing, and two rows of one name could not be told apart where they are printed
void SeverityTable::check() const {
  if (rows_.empty()) throw std::invalid_argument("a severity table holds at least one severity");
  for (std::size_t i = 0; i < rows_.size(); ++i) {
    if (rows_[i].name.empty()) throw std::invalid_argument("the severity at " + std::to_string(i) + " has no name");
    for (std::size_t j = i + 1; j < rows_.size(); ++j)
      if (rows_[i].name == rows_[j].name)
        throw std::invalid_argument("the severity table holds two severities named " + rows_[i].name);
  }
}

}  // namespace finding
}  // namespace core
}  // namespace drift
