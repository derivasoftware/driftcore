// viewer_theme: what the core's theme writes for one of the viewer's pages (DS-1095). Built with the tests and never
// shipped; the pages carry what it writes between their theme markers, and tools/theme.py rewrites them with it.
//   viewer_theme <page>     viewer, viewer-night, live
#include <iostream>
#include <string>

#include "drift/core/theme/Theme.hpp"
#include "drift/core/theme/Writers.hpp"
#include "drift/core/viewer/ViewerPalette.hpp"

int main(int argc, char** argv) {
  const drift::core::theme::Theme theme(drift::core::viewer::ViewerPalette::palette());
  const auto writers = drift::core::theme::ThemeWriterFactory::of(theme);
  const auto pages = drift::core::viewer::ViewerPalette::pages();
  if (argc != 2 || !pages.count(argv[1])) {
    std::cerr << "usage: viewer_theme <page>; the pages:";
    for (const auto& p : pages) std::cerr << " " << p.first;
    std::cerr << "\n";
    return 2;
  }
  std::cout << writers.at(argv[1])->write(theme);
  return 0;
}
