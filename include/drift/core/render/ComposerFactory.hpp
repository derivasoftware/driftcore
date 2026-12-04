#ifndef DRIFTCORE_RENDER_COMPOSERFACTORY_HPP
#define DRIFTCORE_RENDER_COMPOSERFACTORY_HPP

#include <memory>
#include <string>

#include "drift/core/render/IComposer.hpp"
#include "drift/core/render/Layout.hpp"

namespace drift {
namespace core {
namespace render {

/// The one place that names the composers (DS-400), one per kind of diagram and technology: what composes a `kind`
/// ("boxes", "sequence") drawn in `technology` ("svg", "text"), with that technology's metrics, reading the language's
/// words by `notation`, which outlives the composer. A kind or a technology it has no composer for throws
/// std::invalid_argument.
class ComposerFactory {
 public:
  static std::unique_ptr<IComposer> of(const std::string& kind, const std::string& technology, const Metrics& metrics,
                                       const Notation& notation);
  // a temporary notation is refused: the composer keeps a reference to it (DS-864)
  static std::unique_ptr<IComposer> of(const std::string& kind, const std::string& technology, const Metrics& metrics,
                                       const Notation&& notation) = delete;
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_COMPOSERFACTORY_HPP
