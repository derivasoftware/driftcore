#include "drift/core/render/ComposerFactory.hpp"

#include <stdexcept>

#include "drift/core/render/BoxesSvgComposer.hpp"
#include "drift/core/render/BoxesTextComposer.hpp"
#include "drift/core/render/SequenceComposer.hpp"
#include "drift/core/render/TableComposer.hpp"

namespace drift {
namespace core {
namespace render {

std::unique_ptr<IComposer> ComposerFactory::of(const std::string& kind, const std::string& technology, const Metrics& metrics,
                                               const Notation& notation) {
  if (kind == "boxes" && technology == "svg") return std::make_unique<BoxesSvgComposer>(metrics, notation);
  if (kind == "boxes" && technology == "text") return std::make_unique<BoxesTextComposer>(metrics, notation);
  if (kind == "sequence" && (technology == "svg" || technology == "text"))
    return std::make_unique<SequenceComposer>(metrics, notation);  // one engine, the sink's metrics
  if (kind == "table" && (technology == "svg" || technology == "text"))
    return std::make_unique<TableComposer>(metrics);  // one engine, the sink's metrics
  throw std::invalid_argument("no composer of " + kind + " drawn in " + technology);
}

}  // namespace render
}  // namespace core
}  // namespace drift
