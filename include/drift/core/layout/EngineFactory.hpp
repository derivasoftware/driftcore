#ifndef DRIFTCORE_LAYOUT_ENGINEFACTORY_HPP
#define DRIFTCORE_LAYOUT_ENGINEFACTORY_HPP

#include <memory>

#include "drift/core/layout/IEngine.hpp"
#include "drift/core/layout/IRouter.hpp"
#include "drift/core/layout/ISequenceEngine.hpp"
#include "drift/core/layout/ITableEngine.hpp"
#include "drift/core/layout/SequenceSpacing.hpp"
#include "drift/core/layout/Spacing.hpp"
#include "drift/core/layout/TableSpacing.hpp"

namespace drift {
namespace core {
namespace layout {

/// The one place that names the layout's engines (DS-392); whoever places is handed an IEngine.
class EngineFactory {
 public:
  /// The engine that packs nested boxes in shelves, fixed places and trees: the scene's.
  static std::unique_ptr<IEngine> packing();
  /// The engine that layers boxes along their edges, leaving `spacing`, its edges run by `router`: orthogonally when
  /// it is handed none. Render's.
  static std::unique_ptr<IEngine> layered(const Spacing& spacing, std::unique_ptr<IRouter> router = nullptr);
  /// The engine that places a sequence's lanes, rows and frames with `spacing`, the sink's (DS-464): the stacked one.
  static std::unique_ptr<ISequenceEngine> sequence(const SequenceSpacing& spacing);
  /// The engine that places a table's columns, rows and lines with `spacing`, the sink's (DS-464): the grid one.
  static std::unique_ptr<ITableEngine> table(const TableSpacing& spacing);
};

}  // namespace layout
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_LAYOUT_ENGINEFACTORY_HPP
