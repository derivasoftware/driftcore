#include "drift/core/layout/EngineFactory.hpp"

#include <utility>

#include "drift/core/layout/GridEngine.hpp"
#include "drift/core/layout/LayeredEngine.hpp"
#include "drift/core/layout/PackingEngine.hpp"
#include "drift/core/layout/RouterFactory.hpp"
#include "drift/core/layout/StackedEngine.hpp"

namespace drift {
namespace core {
namespace layout {

std::unique_ptr<IEngine> EngineFactory::packing() { return std::make_unique<PackingEngine>(); }

std::unique_ptr<IEngine> EngineFactory::layered(const Spacing& spacing, std::unique_ptr<IRouter> router) {
  return std::make_unique<LayeredEngine>(spacing, router ? std::move(router) : RouterFactory::orthogonal(spacing));
}

std::unique_ptr<ISequenceEngine> EngineFactory::sequence(const SequenceSpacing& spacing) {
  return std::make_unique<StackedEngine>(spacing);
}

std::unique_ptr<ITableEngine> EngineFactory::table(const TableSpacing& spacing) { return std::make_unique<GridEngine>(spacing); }

}  // namespace layout
}  // namespace core
}  // namespace drift
