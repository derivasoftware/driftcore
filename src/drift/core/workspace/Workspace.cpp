#include "drift/core/workspace/Workspace.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <utility>

#include "drift/core/workspace/QualifiedNames.hpp"

namespace drift {
namespace core {
namespace workspace {

Workspace::Workspace(std::vector<Root> roots) : roots_(std::move(roots)) {
  if (roots_.empty()) throw std::invalid_argument("a workspace reads one root at least");
  for (std::size_t i = 0; i < roots_.size(); ++i) {
    if (!QualifiedNames::isRootName(roots_[i].name))
      throw std::invalid_argument("the root of " + roots_[i].folder + " is named '" + roots_[i].name +
                                  "', which no written name can reach: a root's name is not empty and holds no space, @ or colon");
    if (roots_[i].handed) {
      checkHanded(roots_[i]);
      folders_.emplace_back();  // a handed root has no folder and touches no disk
    } else {
      folders_.push_back(normalFolder(roots_[i].folder));
    }
    for (std::size_t j = 0; j < i; ++j) {
      if (roots_[j].name == roots_[i].name)
        throw std::invalid_argument("two roots are named " + roots_[i].name + ": " + roots_[j].folder + " and " + roots_[i].folder +
                                    "; " + roots_[i].name + ":name would mean either");
      if (!roots_[i].handed && !roots_[j].handed && folders_[j] == folders_[i])
        throw std::invalid_argument("two roots read one folder, " + roots_[i].folder + ": " + roots_[j].name + " and " + roots_[i].name +
                                    "; its files would be of either");
    }
  }
}

namespace {

/// A handed file's path is relative, inside its root, in generic form: no empty, `.` or `..` part, no leading slash.
void checkHandedPath(const Root& root, const std::string& path) {
  const auto refuse = [&](const std::string& why) {
    throw std::invalid_argument("root " + root.name + " is handed a file at '" + path + "', " + why +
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

/// Whether a handed file is hidden: one of its parts starts with a dot, as a folder walk skips .git and .venv.
bool hidden(const std::string& path) {
  std::size_t start = 0;
  while (start < path.size()) {
    if (path[start] == '.') return true;
    const std::size_t slash = path.find('/', start);
    if (slash == std::string::npos) break;
    start = slash + 1;
  }
  return false;
}

}  // namespace

void Workspace::checkHanded(const Root& root) {
  std::vector<std::string> paths;
  for (const File& file : root.files) {
    checkHandedPath(root, file.path);
    paths.push_back(file.path);
  }
  std::sort(paths.begin(), paths.end());
  const auto twice = std::adjacent_find(paths.begin(), paths.end());
  if (twice != paths.end())
    throw std::invalid_argument("root " + root.name + " is handed two files at " + *twice + "; its bytes would be either's");
}

std::optional<std::pair<std::size_t, std::string>> Workspace::handedOf(const std::string& path) const {
  const std::size_t colon = path.find(':');
  if (colon == std::string::npos || colon == 0) return std::nullopt;
  for (std::size_t r = 0; r < roots_.size(); ++r)
    if (roots_[r].handed && path.compare(0, colon, roots_[r].name) == 0 && roots_[r].name.size() == colon)
      return std::make_pair(r, path.substr(colon + 1));
  return std::nullopt;
}

std::filesystem::path Workspace::normalFolder(const std::string& folder) {
  std::filesystem::path normal = std::filesystem::weakly_canonical(std::filesystem::absolute(folder));
  if (!normal.has_filename()) normal = normal.parent_path();  // `x/` is the folder x
  return normal;
}

std::optional<std::size_t> Workspace::rootOf(const std::string& path) const {
  namespace fs = std::filesystem;
  if (const auto handed = handedOf(path)) return handed->first;
  const fs::path file = fs::weakly_canonical(fs::absolute(path));
  std::optional<std::size_t> best;
  std::size_t depth = 0;
  for (std::size_t r = 0; r < roots_.size(); ++r) {
    if (roots_[r].handed) continue;
    const fs::path& folder = folders_[r];
    auto f = file.begin();
    std::size_t parts = 0;
    bool inside = true;
    for (auto p = folder.begin(); p != folder.end(); ++p) {
      if (p->empty()) continue;  // the empty last part of a folder that ends in a separator
      if (f == file.end() || *f != *p) {
        inside = false;
        break;
      }
      ++f;
      ++parts;
    }
    if (inside && (!best || parts > depth)) best = r, depth = parts;
  }
  return best;
}

std::vector<std::string> Workspace::files(const std::string& extension) const {
  namespace fs = std::filesystem;
  std::vector<std::string> out;
  for (std::size_t r = 0; r < roots_.size(); ++r) {
    std::vector<std::string> mine;
    if (roots_[r].handed) {
      for (const File& file : roots_[r].files)
        if (!hidden(file.path) && fs::path(file.path).extension() == extension) mine.push_back(file.path);
      std::sort(mine.begin(), mine.end());
      for (const std::string& relative : mine) out.push_back(roots_[r].name + ":" + relative);
      continue;
    }
    for (auto it = fs::recursive_directory_iterator(roots_[r].folder); it != fs::recursive_directory_iterator(); ++it) {
      const fs::directory_entry& entry = *it;
      const std::string name = entry.path().filename().string();
      if (!name.empty() && name[0] == '.') {
        if (entry.is_directory()) it.disable_recursion_pending();
        continue;
      }
      if (entry.is_symlink() || !entry.is_regular_file() || entry.path().extension() != extension) continue;
      const std::string path = entry.path().generic_string();
      if (rootOf(path) == r) mine.push_back(path);  // a root inside another keeps its own files
    }
    std::sort(mine.begin(), mine.end());
    out.insert(out.end(), mine.begin(), mine.end());
  }
  return out;
}

std::string Workspace::text(const std::string& path) const {
  if (const auto handed = handedOf(path)) {
    for (const File& file : roots_[handed->first].files)
      if (file.path == handed->second) return file.bytes;
    throw std::invalid_argument("root " + roots_[handed->first].name + " was handed no file at " + handed->second);
  }
  std::ifstream in(path, std::ios::binary);
  if (!in) throw std::runtime_error("cannot read " + path);
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

bool Workspace::loaded(const std::string& name) const {
  return std::any_of(roots_.begin(), roots_.end(), [&](const Root& root) { return root.name == name; });
}

std::string Workspace::display(const std::string& path) const {
  namespace fs = std::filesystem;
  if (handedOf(path)) return path;  // already root:relative
  const std::optional<std::size_t> root = rootOf(path);
  if (!root) return path;
  return roots_[*root].name + ":" + fs::weakly_canonical(fs::absolute(path)).lexically_relative(folders_[*root]).generic_string();
}

}  // namespace workspace
}  // namespace core
}  // namespace drift
