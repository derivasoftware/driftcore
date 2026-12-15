#ifndef DRIFTCORE_RULES_COLUMNFORM_HPP
#define DRIFTCORE_RULES_COLUMNFORM_HPP

namespace drift {
namespace core {
namespace rules {

/// How a column of a table reads its cell (DS-347): a field of the row, what the row is (name, id or kind), what is
/// related to it, or whether it holds.
enum class ColumnForm { Field, Property, Related, Holds };

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_COLUMNFORM_HPP
