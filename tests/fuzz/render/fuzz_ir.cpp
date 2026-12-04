// A render-IR file another tool wrote (DCD-09): read and drawn as SVG and as text. A text that is no document is
// refused by an exception; anything else is drawn. Neither may end in a sanitizer report. Built with -DDRIFTCORE_FUZZ=ON.
#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>

#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Svg.hpp"
#include "drift/core/render/Text.hpp"
#include "drift/core/theme/Theme.hpp"
#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"

namespace render = drift::core::render;

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  static const drift::core::theme::Theme theme{sketch::palette()};
  const std::string json(reinterpret_cast<const char*>(data), size);
  const int width = static_cast<int>(size % 3) * 200;
  try {
    const render::IrDocument doc = render::IrDocument::parse(json);
    render::Svg(theme, sketch::notation()).render(doc, width);
    render::Text(theme, sketch::notation()).render(doc, false, width / 8);
  } catch (const std::exception&) {
  }
  return 0;
}
