#include <algorithm>
#include <string>

#include "drift/core/viewer/Assets.hpp"

namespace drift {
namespace core {
namespace viewer {

// the viewer's code, taken from the page once: what every page carries, packed (DS-1357)
const std::string& Assets::viewerCode() {
  static const std::string whole = [] {
    const std::string& page = Assets::page();
    const std::string open = "<script>", close = "</script>";
    const size_t from = page.find(open, page.find("<body>")), to = page.rfind(close);
    if (from == std::string::npos || to == std::string::npos || to < from) return std::string();
    std::string code = page.substr(from + open.size(), to - from - open.size());
    // the scene and the identities it opens framed on change from one page to another: the page writes them outside
    for (const std::string cut : {"const PACKED='/*SCENE*/';", "const FOCUS=/*FOCUS*/;"}) {
      const size_t at = code.find(cut);
      if (at == std::string::npos) return std::string();
      code.erase(at, cut.size());
    }
    // the lines that are a comment and nothing else stay in the source: no reader sees them, and packed they are a
    // seventh of the code
    std::string out;
    for (size_t at = 0; at < code.size();) {
      const size_t end = std::min(code.find('\n', at), code.size() - 1) + 1, first = code.find_first_not_of(" \t", at);
      if (code.compare(first, 2, "//") != 0) out.append(code, at, end - at);
      at = end;
    }
    return out;
  }();
  return whole;
}

// the viewer's own styles, taken from the page once: its first stylesheet, ahead of the script (DS-1357)
const std::string& Assets::viewerStyle() {
  static const std::string whole = [] {
    const std::string& page = Assets::page();
    const size_t from = page.find("<script>", page.find("<body>"));
    const std::string open = "<style>", close = "</style>";
    const size_t styleFrom = page.find(open), styleTo = page.find(close, styleFrom);
    if (from == std::string::npos || styleFrom == std::string::npos || styleTo == std::string::npos || styleTo > from)
      return std::string();
    return page.substr(styleFrom + open.size(), styleTo - styleFrom - open.size());
  }();
  return whole;
}

}  // namespace viewer
}  // namespace core
}  // namespace drift
