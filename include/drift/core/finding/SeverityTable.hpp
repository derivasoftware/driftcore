#ifndef DRIFTCORE_FINDING_SEVERITYTABLE_HPP
#define DRIFTCORE_FINDING_SEVERITYTABLE_HPP

#include <cstddef>
#include <vector>

#include "drift/core/finding/SeverityId.hpp"
#include "drift/core/finding/SeverityRow.hpp"

namespace drift {
namespace core {
namespace finding {

/// A language's severities as data (driftcore N3, DS-522): one row per severity, a SeverityId its place. Checked when
/// made: a table with no row, or two rows of one name, throws std::invalid_argument. standard() is DriftSpec's.
class SeverityTable {
 public:
  explicit SeverityTable(std::vector<SeverityRow> rows);
  /// DriftSpec's table (DS-379, DS-386): error fails; warning does not; coverage does not and is kept apart.
  static SeverityTable standard();

  const std::vector<SeverityRow>& rows() const { return rows_; }
  std::size_t size() const { return rows_.size(); }
  /// Whether the table has a row at the place of `id`.
  bool holds(SeverityId id) const { return id.index() < rows_.size(); }
  /// The row of `id`; one the table does not hold throws std::out_of_range.
  const SeverityRow& rowOf(SeverityId id) const;

 private:
  void check() const;

  std::vector<SeverityRow> rows_;
};

}  // namespace finding
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FINDING_SEVERITYTABLE_HPP
