#include "drift/core/workspace/HandedFiles.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace drift {
namespace core {
namespace workspace {

HandedFiles::HandedFiles(std::string name, std::vector<File> files) : name_(std::move(name)), files_(std::move(files)) {
  for (const File& file : files_) checkPath(name_, file.path);
  std::sort(files_.begin(), files_.end(), [](const File& a, const File& b) { return a.path < b.path; });
  const auto twice =
      std::adjacent_find(files_.begin(), files_.end(), [](const File& a, const File& b) { return a.path == b.path; });
  if (twice != files_.end())
    throw std::invalid_argument("root " + name_ + " is handed two files at " + twice->path + "; its bytes would be either's");
}

void HandedFiles::checkPath(const std::string& root, const std::string& path) {
  const auto refuse = [&](const std::string& why) {
    throw std::invalid_argument("root " + root + " is handed a file at '" + path + "', " + why +
                                ": a handed file's path is relative and inside its root");
  };
  if (path.empty()) refuse("an empty path");
  if (path.front() == '/' || path.find('\\') != std::string::npos) refuse("not relative and in generic form");
  std::size_t start = 0;
  while (start <= path.size()) {
    const std::size_t end = std::min(path.find('/', start), path.size());
    const std::string part = path.substr(start, end - start);
    if (part.empty() || part == "." || part == "..") refuse("with an empty, . or .. part");
    start = end + 1;
  }
}

bool HandedFiles::hidden(const std::string& path) {
  std::size_t start = 0;
  while (start < path.size()) {
    if (path[start] == '.') return true;
    const std::size_t slash = path.find('/', start);
    if (slash == std::string::npos) break;
    start = slash + 1;
  }
  return false;
}

std::vector<std::string> HandedFiles::files(const std::string& extension) const {
  std::vector<std::string> out;
  for (const File& file : files_)  // already in path order
    if (!hidden(file.path) && std::filesystem::path(file.path).extension() == extension) out.push_back(name_ + ":" + file.path);
  return out;
}

std::optional<std::size_t> HandedFiles::depth(const std::string& path) const {
  if (path.size() > name_.size() && path[name_.size()] == ':' && path.compare(0, name_.size(), name_) == 0)
    return std::numeric_limits<std::size_t>::max();
  return std::nullopt;
}

std::string HandedFiles::relative(const std::string& path) const { return path.substr(name_.size() + 1); }

std::string HandedFiles::text(const std::string& path) const {
  const std::string inside = relative(path);
  const auto at = std::lower_bound(files_.begin(), files_.end(), inside, [](const File& f, const std::string& p) { return f.path < p; });
  if (at == files_.end() || at->path != inside) throw std::invalid_argument("root " + name_ + " was handed no file at " + inside);
  return at->bytes;
}

}  // namespace workspace
}  // namespace core
}  // namespace drift
