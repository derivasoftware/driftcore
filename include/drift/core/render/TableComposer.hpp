#ifndef DRIFTCORE_RENDER_TABLECOMPOSER_HPP
#define DRIFTCORE_RENDER_TABLECOMPOSER_HPP

#include "drift/core/render/Figure.hpp"
#include "drift/core/render/IComposer.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"

namespace drift {
namespace core {
namespace render {

/// A table composed for a sink (DS-464): projected into the layout's table graph, as the sink writes its cells, and
/// placed by its table engine with the sink's metrics, the same proportions in pixels or in cells.
class TableComposer : public IComposer {
 public:
  explicit TableComposer(const Metrics& metrics) : metrics_(metrics) {}
  using IComposer::compose;  // a temporary document is not composed (DS-725)
  Figure compose(const IrDocument& doc, int width) const override;

 private:
  const Metrics metrics_;
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_TABLECOMPOSER_HPP
