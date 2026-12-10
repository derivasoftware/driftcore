#include "drift/core/workspace/HandedVersions.hpp"

#include <stdexcept>

namespace drift {
namespace core {
namespace workspace {

void HandedVersions::add(std::string version, std::vector<Root> roots) {
  if (version.empty()) throw std::invalid_argument("a handed version has a name");
  if (roots.empty()) throw std::invalid_argument("version " + version + " is handed no root");
  for (const auto& known : versions_)
    if (known.first == version) throw std::invalid_argument("version " + version + " is handed twice");
  versions_.emplace_back(std::move(version), std::move(roots));
}

std::vector<std::string> HandedVersions::versions() const {
  std::vector<std::string> out;
  out.reserve(versions_.size());
  for (const auto& known : versions_) out.push_back(known.first);
  return out;
}

std::vector<Root> HandedVersions::roots(const std::string& version) const {
  for (const auto& known : versions_)
    if (known.first == version) return known.second;
  throw std::invalid_argument("no version " + version + " was handed");
}

}  // namespace workspace
}  // namespace core
}  // namespace drift
