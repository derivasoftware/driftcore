#ifndef DRIFTCORE_RENDER_SEQUENCECOMPOSER_HPP
#define DRIFTCORE_RENDER_SEQUENCECOMPOSER_HPP

#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Figure.hpp"
#include "drift/core/render/IComposer.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"

namespace drift {
namespace core {
namespace render {

/// A sequence composed for a sink (DS-464): projected into the layout's sequence graph and placed by its sequence
/// engine with the sink's metrics, the same proportions in pixels or in cells, its marks given the least room they need.
class SequenceComposer : public IComposer {
 public:
  SequenceComposer(const Metrics& metrics, const Notation& notation) : metrics_(metrics), notation_(notation) {}
  // a temporary is refused: this keeps a reference to it (DS-864)
  SequenceComposer(const Metrics& metrics, const Notation&& notation) = delete;
  using IComposer::compose;  // a temporary document is not composed (DS-725)
  Figure compose(const IrDocument& doc, int width) const override;

 private:
  const Metrics metrics_;
  const Notation& notation_;
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_SEQUENCECOMPOSER_HPP
