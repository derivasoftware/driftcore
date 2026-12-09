#include "drift/core/workspace/Workspace.hpp"

#include <algorithm>
#include <filesystem>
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
    folders_.push_back(normalFolder(roots_[i].folder));
    for (std::size_t j = 0; j < i; ++j) {
      if (roots_[j].name == roots_[i].name)
        throw std::invalid_argument("two roots are named " + roots_[i].name + ": " + roots_[j].folder + " and " + roots_[i].folder +
                                    "; " + roots_[i].name + ":name would mean either");
      if (folders_[j] == folders_[i])
        throw std::invalid_argument("two roots read one folder, " + roots_[i].folder + ": " + roots_[j].name + " and " + roots_[i].name +
                                    "; its files would be of either");
    }
  }
}

std::filesystem::path Workspace::normalFolder(const std::string& folder) {
  std::filesystem::path normal = std::filesystem::weakly_canonical(std::filesystem::absolute(folder));
  if (!normal.has_filename()) normal = normal.parent_path();  // `x/` is the folder x
  return normal;
}

std::optional<std::size_t> Workspace::rootOf(const std::string& path) const {
  namespace fs = std::filesystem;
  const fs::path file = fs::weakly_canonical(fs::absolute(path));
  std::optional<std::size_t> best;
  std::size_t depth = 0;
  for (std::size_t r = 0; r < roots_.size(); ++r) {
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

bool Workspace::loaded(const std::string& name) const {
  return std::any_of(roots_.begin(), roots_.end(), [&](const Root& root) { return root.name == name; });
}

std::string Workspace::display(const std::string& path) const {
  namespace fs = std::filesystem;
  const std::optional<std::size_t> root = rootOf(path);
  if (!root) return path;
  return roots_[*root].name + ":" + fs::weakly_canonical(fs::absolute(path)).lexically_relative(folders_[*root]).generic_string();
}

}  // namespace workspace
}  // namespace core
}  // namespace drift
