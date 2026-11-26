#include "drift/core/render/BoxesTextComposer.hpp"

namespace drift {
namespace core {
namespace render {

Figure BoxesTextComposer::compose(const IrDocument& doc, int width) const {
  Figure figure;
  figure.owned = doc.bundled();
  figure.layout = Layout(metrics_, notation_).place(figure.owned, width);
  return figure;
}

}  // namespace render
}  // namespace core
}  // namespace drift
