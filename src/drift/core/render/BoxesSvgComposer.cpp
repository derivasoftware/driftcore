#include "drift/core/render/BoxesSvgComposer.hpp"

namespace drift {
namespace core {
namespace render {

Figure BoxesSvgComposer::compose(const IrDocument& doc, int width) const {
  Figure figure;
  figure.owned = doc.bundled();
  figure.layout = Layout(metrics_, notation_).place(figure.owned, width, true);
  return figure;
}

}  // namespace render
}  // namespace core
}  // namespace drift
