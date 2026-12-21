#include <string>

#include "drift/core/viewer/Assets.hpp"

namespace drift {
namespace core {
namespace viewer {

namespace {

// the viewer's code and its own styles, taken from the page once: what every page carries, packed (DS-1357)
struct Parts {
  std::string code;
  std::string style;
};

const Parts& parts() {
  static const Parts whole = [] {
    Parts out;
    const std::string& page = Assets::page();
    const std::string open = "<script>", close = "</script>";
    const size_t from = page.find(open, page.find("<body>")), to = page.rfind(close);
    if (from == std::string::npos || to == std::string::npos || to < from) return out;
    std::string code = page.substr(from + open.size(), to - from - open.size());
    // the scene and the identities it opens framed on change from one page to another: the page writes them outside
    for (const std::string cut : {"const PACKED='/*SCENE*/';", "const FOCUS=/*FOCUS*/;"}) {
      const size_t at = code.find(cut);
      if (at == std::string::npos) return out;
      code.erase(at, cut.size());
    }
    out.code = code;
    const std::string styleOpen = "<style>", styleClose = "</style>";
    const size_t styleFrom = page.find(styleOpen), styleTo = page.find(styleClose, styleFrom);
    if (styleFrom != std::string::npos && styleTo != std::string::npos && styleTo < from)
      out.style = page.substr(styleFrom + styleOpen.size(), styleTo - styleFrom - styleOpen.size());
    return out;
  }();
  return whole;
}

}  // namespace

const std::string& Assets::viewerCode() { return parts().code; }

const std::string& Assets::viewerStyle() { return parts().style; }

}  // namespace viewer
}  // namespace core
}  // namespace drift
