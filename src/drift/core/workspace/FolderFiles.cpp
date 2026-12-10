#include "drift/core/workspace/FolderFiles.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace drift {
namespace core {
namespace workspace {

FolderFiles::FolderFiles(std::string folder) : given_(std::move(folder)), normal_(normal(given_)) {}

std::filesystem::path FolderFiles::normal(const std::string& folder) {
  std::filesystem::path normal = std::filesystem::weakly_canonical(std::filesystem::absolute(folder));
  if (!normal.has_filename()) normal = normal.parent_path();  // `x/` is the folder x
  return normal;
}

std::vector<std::string> FolderFiles::files(const std::string& extension) const {
  namespace fs = std::filesystem;
  std::vector<std::string> out;
  for (auto it = fs::recursive_directory_iterator(given_); it != fs::recursive_directory_iterator(); ++it) {
    const fs::directory_entry& entry = *it;
    const std::string name = entry.path().filename().string();
    if (!name.empty() && name[0] == '.') {
      if (entry.is_directory()) it.disable_recursion_pending();
      continue;
    }
    if (entry.is_symlink() || !entry.is_regular_file() || entry.path().extension() != extension) continue;
    out.push_back(entry.path().generic_string());
  }
  std::sort(out.begin(), out.end());
  return out;
}

std::optional<std::size_t> FolderFiles::depth(const std::string& path) const {
  namespace fs = std::filesystem;
  const fs::path file = fs::weakly_canonical(fs::absolute(path));
  auto f = file.begin();
  std::size_t parts = 0;
  for (auto p = normal_.begin(); p != normal_.end(); ++p) {
    if (p->empty()) continue;  // the empty last part of a folder that ends in a separator
    if (f == file.end() || *f != *p) return std::nullopt;
    ++f;
    ++parts;
  }
  return parts;
}

std::string FolderFiles::relative(const std::string& path) const {
  namespace fs = std::filesystem;
  return fs::weakly_canonical(fs::absolute(path)).lexically_relative(normal_).generic_string();
}

std::string FolderFiles::text(const std::string& path) const {
  std::ifstream in(path, std::ios::binary);
  if (!in) throw std::runtime_error("cannot read " + path);
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

}  // namespace workspace
}  // namespace core
}  // namespace drift
