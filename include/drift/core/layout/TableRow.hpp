#ifndef DRIFTCORE_LAYOUT_TABLEROW_HPP
#define DRIFTCORE_LAYOUT_TABLEROW_HPP

#include <vector>

#include "drift/core/layout/TableText.hpp"

namespace drift {
namespace core {
namespace layout {

/// A row of a table to place (DS-464): its label, and its cells column by column.
struct TableRow {
  TableText label;
  std::vector<TableText> cells;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_TABLEROW_HPP
