#ifndef DRIFT_CORE_FACTS_VALUES_HPP
#define DRIFT_CORE_FACTS_VALUES_HPP

#include <cstdint>
#include <string_view>
#include <utility>

#include "drift/core/facts/ValueIterator.hpp"
#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/CsrRange.hpp"
#include "drift/core/memory/Strings.hpp"

namespace drift {
namespace core {
namespace facts {

/// An entity's fields as (field, text), in the order written: a view over a sealed FactBase, read in place
/// (DS-1208). Valid as long as the base it came from; never stored in a row.
class Values {
 public:
  using value_type = std::pair<std::uint32_t, std::string_view>;

  Values(drift::core::memory::CsrRange rows, const drift::core::memory::Column<std::uint32_t>& field,
         const drift::core::memory::Column<std::uint32_t>& text, const drift::core::memory::Strings& names)
      : rows_(rows), field_(&field), text_(&text), names_(&names) {}
  std::uint32_t size() const noexcept { return rows_.size(); }
  bool empty() const noexcept { return rows_.empty(); }
  /// The i-th value: its field row and its text.
  std::pair<std::uint32_t, std::string_view> operator[](std::uint32_t i) const { return *ValueIterator(rows_.first + i, *field_, *text_, *names_); }
  ValueIterator begin() const { return ValueIterator(rows_.first, *field_, *text_, *names_); }
  ValueIterator end() const { return ValueIterator(rows_.last, *field_, *text_, *names_); }

 private:
  drift::core::memory::CsrRange rows_;                        ///< the entity's value rows
  const drift::core::memory::Column<std::uint32_t>* field_;  ///< the base's field of each value row
  const drift::core::memory::Column<std::uint32_t>* text_;   ///< the base's text of each value row
  const drift::core::memory::Strings* names_;                ///< the base's texts
};

}  // namespace facts
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_FACTS_VALUES_HPP
