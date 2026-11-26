#ifndef DRIFTCORE_LAYOUT_TABLEGRAPH_HPP
#define DRIFTCORE_LAYOUT_TABLEGRAPH_HPP

#include <vector>

#include "drift/core/layout/TableRow.hpp"
#include "drift/core/layout/TableText.hpp"

namespace drift {
namespace core {
namespace layout {

/// A table to place (DS-464), knowing nothing of what it stands for: its corner, its column headings and its rows.
struct TableGraph {
  TableText corner;
  std::vector<TableText> columns;
  std::vector<TableRow> rows;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_TABLEGRAPH_HPP
