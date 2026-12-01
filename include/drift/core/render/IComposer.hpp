#ifndef DRIFTCORE_RENDER_ICOMPOSER_HPP
#define DRIFTCORE_RENDER_ICOMPOSER_HPP

#include "drift/core/render/Figure.hpp"
#include "drift/core/render/Ir.hpp"

namespace drift {
namespace core {
namespace render {

/// What composes one kind of diagram for one technology (DS-400): a document in, its figure out, placed with the
/// technology's metrics within `width` (in its units; 0 = unbounded). ComposerFactory names them.
class IComposer {
 public:
  virtual ~IComposer() = default;
  /// The figure of `doc`, within `width`.
  virtual Figure compose(const IrDocument& doc, int width) const = 0;
  /// A temporary document is not composed (DS-725): a figure may point into the document it was composed from, which
  /// must outlive it, and a temporary ends with the call's full expression.
  Figure compose(const IrDocument&& doc, int width) const = delete;
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_ICOMPOSER_HPP
