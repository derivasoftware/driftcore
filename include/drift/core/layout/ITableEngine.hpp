#ifndef DRIFTCORE_LAYOUT_ITABLEENGINE_HPP
#define DRIFTCORE_LAYOUT_ITABLEENGINE_HPP

#include "drift/core/layout/TableGraph.hpp"
#include "drift/core/layout/TablePlacement.hpp"

namespace drift {
namespace core {
namespace layout {

/// A table engine (DS-464): a table graph in, where its columns, rows and lines land out.
class ITableEngine {
 public:
  virtual ~ITableEngine() = default;
  /// Each column, row and cell of `graph` placed; the same graph is placed the same way every time.
  virtual TablePlacement place(const TableGraph& graph) const = 0;
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_ITABLEENGINE_HPP
