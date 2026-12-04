#ifndef DRIFTCORE_RENDER_BOXESSVGCOMPOSER_HPP
#define DRIFTCORE_RENDER_BOXESSVGCOMPOSER_HPP

#include "drift/core/render/Notation.hpp"
#include "drift/core/render/Figure.hpp"
#include "drift/core/render/IComposer.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"

namespace drift {
namespace core {
namespace render {

/// A box diagram composed for SVG (DS-400): laid out in pixels, its edges routed as its kind is drawn (DS-443).
class BoxesSvgComposer : public IComposer {
 public:
  BoxesSvgComposer(const Metrics& metrics, const Notation& notation) : metrics_(metrics), notation_(notation) {}
  // a temporary is refused: this keeps a reference to it (DS-864)
  BoxesSvgComposer(const Metrics& metrics, const Notation&& notation) = delete;
  using IComposer::compose;  // a temporary document is not composed (DS-725)
  Figure compose(const IrDocument& doc, int width) const override;

 private:
  const Metrics metrics_;
  const Notation& notation_;
};

}  // namespace render
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RENDER_BOXESSVGCOMPOSER_HPP
