#include "drift/core/workspace/QualifiedNames.hpp"

#include <cstddef>

namespace drift {
namespace core {
namespace workspace {

Qualified QualifiedNames::split(const std::string& written) {
  for (std::size_t i = 0; i < written.size(); ++i) {
    if (written[i] != ':') continue;
    const bool single = (i + 1 >= written.size() || written[i + 1] != ':') && (i == 0 || written[i - 1] != ':');
    if (!single) {
      ++i;  // skip the pair: `::` belongs to the name
      continue;
    }
    const std::string root = written.substr(0, i);
    if (i + 1 == written.size() || written[i + 1] == '/' || !isRootName(root)) break;  // `http://` is a URL, no root
    return Qualified{root, written.substr(i + 1)};
  }
  return Qualified{"", written};
}

bool QualifiedNames::isRootName(const std::string& name) { return !name.empty() && name.find_first_of(" \t@:") == std::string::npos; }

}  // namespace workspace
}  // namespace core
}  // namespace drift
