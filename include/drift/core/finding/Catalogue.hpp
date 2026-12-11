#ifndef DRIFTCORE_FINDING_CATALOGUE_HPP
#define DRIFTCORE_FINDING_CATALOGUE_HPP

#include <cstddef>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "drift/core/finding/CodeId.hpp"
#include "drift/core/finding/CodeRow.hpp"
#include "drift/core/finding/Finding.hpp"
#include "drift/core/finding/Location.hpp"
#include "drift/core/finding/SeverityId.hpp"
#include "drift/core/finding/SeverityRow.hpp"
#include "drift/core/finding/SeverityTable.hpp"

namespace drift {
namespace core {
namespace finding {

/// One language's findings catalogue (driftcore N3, DS-522, DS-379), over the language's Code
/// enum. One row per value of Code, in Code's order, `Code::last_` the language's last code, so a row
/// is read by its code's place. A language whose codes are data has no enum: its Code is CodeId, and its codes are as
/// many as the rows it hands, each row's id its place (DS-598). Checked when made: a code with no row, two rows of one code or of one printed code, a
/// row out of Code's order, or a row whose severity the table does not hold throws std::invalid_argument naming it.
/// Row is CodeRow<Code> or a row the language derives from it.
template <class Code, class Row = CodeRow<Code>>
class Catalogue {
 public:
  /// The catalogue of `rows` over `severities`, checked as the class says (std::invalid_argument naming what is wrong).
  Catalogue(std::vector<Row> rows, const SeverityTable& severities) : rows_(std::move(rows)), severities_(severities) {
    checkEveryCodeHasOneRow();
    checkOrder();
    checkSeverities();
  }

  const std::vector<Row>& rows() const { return rows_; }
  /// The row of `code`: one slot, by its place in Code. A CodeId past the rows, which no enum can name, throws
  /// std::out_of_range naming its place (DS-598): a code read at run time is checked, never read past the rows.
  const Row& rowOf(Code code) const {
    if constexpr (std::is_same_v<Code, CodeId>)
      if (indexOf(code) >= rows_.size())
        throw std::out_of_range("the catalogue holds no code at place " + std::to_string(indexOf(code)) + ": it has " +
                                std::to_string(rows_.size()) + " rows");
    return rows_[indexOf(code)];
  }
  /// The row whose printed code is `code`, or nullptr when the catalogue has none.
  const Row* codeOf(const std::string& code) const {
    for (const Row& row : rows_)
      if (row.code == code) return &row;
    return nullptr;
  }
  const SeverityTable& severities() const { return severities_; }
  const SeverityRow& severityOf(SeverityId severity) const { return severities_.rowOf(severity); }
  /// The one maker of a finding: its printed code and its severity are its row's.
  Finding finding(Code code, std::string message, Location location, std::string subject = "") const {
    const Row& row = rowOf(code);
    return {row.code, row.severity, std::move(message), std::move(location), std::move(subject), {}};  // binding nothing more yet
  }

 private:
  static std::size_t indexOf(Code code) {
    if constexpr (std::is_same_v<Code, CodeId>)
      return code.index();
    else
      return static_cast<std::size_t>(code);
  }
  // an enum's codes run to Code::last_; codes that are data are as many as the rows (DS-598)
  std::size_t codeCount() const {
    if constexpr (std::is_same_v<Code, CodeId>)
      return rows_.size();
    else
      return indexOf(Code::last_) + 1;
  }

  // the code of the row before a place, to name a code the catalogue lacks (it has no row to name it by)
  std::string after(std::size_t index) const {
    for (std::size_t i = index; i-- > 0;)
      for (const Row& row : rows_)
        if (indexOf(row.id) == i) return " (after " + row.code + ")";
    return " (the first)";
  }

  void checkEveryCodeHasOneRow() const {
    const std::size_t count = codeCount();
    std::vector<const Row*> byCode(count, nullptr);
    for (const Row& row : rows_) {
      if (indexOf(row.id) >= count)
        throw std::invalid_argument("the catalogue's row " + row.code + " names a Code past " +
                                    (std::is_same_v<Code, CodeId> ? "its last row" : "Code::last_"));
      const Row*& slot = byCode[indexOf(row.id)];
      if (slot != nullptr)
        throw std::invalid_argument("the catalogue has two rows for one Code: " + slot->code + " and " + row.code);
      slot = &row;
    }
    for (std::size_t i = 0; i < count; ++i)
      if (byCode[i] == nullptr)
        throw std::invalid_argument("the catalogue has no row for Code value " + std::to_string(i) + after(i));
    for (std::size_t i = 0; i < rows_.size(); ++i)
      for (std::size_t j = i + 1; j < rows_.size(); ++j)
        if (rows_[i].code == rows_[j].code)
          throw std::invalid_argument("the catalogue prints two codes as " + rows_[i].code);
  }

  void checkOrder() const {
    for (std::size_t i = 0; i < rows_.size(); ++i)
      if (indexOf(rows_[i].id) != i)
        throw std::invalid_argument("the catalogue is out of the order of Code at " + rows_[i].code + ": it is row " +
                                    std::to_string(i) + ", its Code value is " + std::to_string(indexOf(rows_[i].id)));
  }

  void checkSeverities() const {
    for (const Row& row : rows_)
      if (!severities_.holds(row.severity))
        throw std::invalid_argument("the catalogue's row " + row.code + " names severity " +
                                    std::to_string(row.severity.index()) + ", outside its table of " +
                                    std::to_string(severities_.size()) + " severities");
  }

  std::vector<Row> rows_;
  SeverityTable severities_;
};

}  // namespace finding
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FINDING_CATALOGUE_HPP
