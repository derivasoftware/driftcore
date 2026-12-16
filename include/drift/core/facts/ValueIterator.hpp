#ifndef DRIFT_CORE_FACTS_VALUEITERATOR_HPP
#define DRIFT_CORE_FACTS_VALUEITERATOR_HPP

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string_view>
#include <utility>

#include "drift/core/memory/Column.hpp"
#include "drift/core/memory/Strings.hpp"

namespace drift {
namespace core {
namespace facts {

/// Walks an entity's values in a sealed FactBase, making each (field, text) when it is read: nothing is copied out of
/// the base (DS-1208).
class ValueIterator {
 public:
  using iterator_category = std::forward_iterator_tag;
  using value_type = std::pair<std::uint32_t, std::string_view>;
  using difference_type = std::ptrdiff_t;
  using pointer = void;
  using reference = value_type;

  ValueIterator(const std::uint32_t* at, const drift::core::memory::Column<std::uint32_t>& field,
                const drift::core::memory::Column<std::uint32_t>& text, const drift::core::memory::Strings& names)
      : at_(at), field_(&field), text_(&text), names_(&names) {}
  /// The value it is at: its field row and its text.
  std::pair<std::uint32_t, std::string_view> operator*() const { return {(*field_)[*at_], names_->view((*text_)[*at_])}; }
  ValueIterator& operator++() {
    ++at_;
    return *this;
  }
  bool operator==(const ValueIterator& other) const { return at_ == other.at_; }
  bool operator!=(const ValueIterator& other) const { return at_ != other.at_; }

 private:
  const std::uint32_t* at_;                                  ///< the value row it is at, in the entity's rows
  const drift::core::memory::Column<std::uint32_t>* field_;  ///< the base's field of each value row
  const drift::core::memory::Column<std::uint32_t>* text_;   ///< the base's text of each value row
  const drift::core::memory::Strings* names_;                ///< the base's texts
};

}  // namespace facts
}  // namespace core
}  // namespace drift

#endif  // DRIFT_CORE_FACTS_VALUEITERATOR_HPP
