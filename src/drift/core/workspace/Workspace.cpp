#include "drift/core/workspace/Workspace.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "drift/core/workspace/FolderFiles.hpp"
#include "drift/core/workspace/HandedFiles.hpp"
#include "drift/core/workspace/QualifiedNames.hpp"

namespace drift {
namespace core {
namespace workspace {

std::shared_ptr<const RootFiles> Workspace::shapeOf(Root& root) {
  if (root.handed) return std::make_shared<HandedFiles>(root.name, std::move(root.files));
  return std::make_shared<FolderFiles>(root.folder);
}

Workspace::Workspace(std::vector<Root> roots) : roots_(std::move(roots)) {
  if (roots_.empty()) throw std::invalid_argument("a workspace reads one root at least");
  for (std::size_t i = 0; i < roots_.size(); ++i) {
    if (!QualifiedNames::isRootName(roots_[i].name))
      throw std::invalid_argument("the root of " + roots_[i].folder + " is named '" + roots_[i].name +
                                  "', which no written name can reach: a root's name is not empty and holds no space, @ or colon");
    shapes_.push_back(shapeOf(roots_[i]));
    roots_[i].files.clear();  // a handed root's files now live in its shape, once
    for (std::size_t j = 0; j < i; ++j) {
      if (roots_[j].name == roots_[i].name)
        throw std::invalid_argument("two roots are named " + roots_[i].name + ": " + roots_[j].folder + " and " + roots_[i].folder +
                                    "; " + roots_[i].name + ":name would mean either");
      const auto mine = shapes_[i]->folder();
      if (mine && mine == shapes_[j]->folder())
        throw std::invalid_argument("two roots read one folder, " + roots_[i].folder + ": " + roots_[j].name + " and " + roots_[i].name +
                                    "; its files would be of either");
    }
  }
}

std::filesystem::path Workspace::normalFolder(const std::string& folder) { return FolderFiles::normal(folder); }

std::optional<std::size_t> Workspace::rootOf(const std::string& path) const {
  std::optional<std::size_t> best;
  std::size_t deepest = 0;
  for (std::size_t r = 0; r < shapes_.size(); ++r) {
    const std::optional<std::size_t> depth = shapes_[r]->depth(path);
    if (depth && (!best || *depth > deepest)) best = r, deepest = *depth;
  }
  return best;
}

std::vector<std::string> Workspace::files(const std::string& extension) const {
  std::vector<std::string> out;
  for (std::size_t r = 0; r < shapes_.size(); ++r) {
    const bool nests = shapes_[r]->folder().has_value();  // only a folder can hold another root's folder
    for (std::string& path : shapes_[r]->files(extension))
      if (!nests || rootOf(path) == r) out.push_back(std::move(path));  // a root inside another keeps its own files
  }
  return out;
}

std::string Workspace::text(const std::string& path) const {
  const std::optional<std::size_t> root = rootOf(path);
  if (!root) throw std::invalid_argument(path + " lies in no root of this workspace");
  return shapes_[*root]->text(path);
}

bool Workspace::loaded(const std::string& name) const {
  return std::any_of(roots_.begin(), roots_.end(), [&](const Root& root) { return root.name == name; });
}

std::string Workspace::display(const std::string& path) const {
  const std::optional<std::size_t> root = rootOf(path);
  if (!root) return path;
  return roots_[*root].name + ":" + shapes_[*root]->relative(path);
}

}  // namespace workspace
}  // namespace core
}  // namespace drift
