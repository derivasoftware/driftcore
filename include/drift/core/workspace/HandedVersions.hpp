#ifndef DRIFTCORE_WORKSPACE_HANDEDVERSIONS_HPP
#define DRIFTCORE_WORKSPACE_HANDEDVERSIONS_HPP

#include <string>
#include <utility>
#include <vector>

#include "drift/core/workspace/Root.hpp"
#include "drift/core/workspace/VersionSource.hpp"

namespace drift {
namespace core {
namespace workspace {

/// The versions a caller hands, in the order handed (DS-1038): what the caller read from git, oldest first, each with
/// its roots. The core keeps them as given.
class HandedVersions : public VersionSource {
 public:
  /// Add a version after those handed. Throw std::invalid_argument: an empty name, a name already handed, or no root.
  void add(std::string version, std::vector<Root> roots);
  std::vector<std::string> versions() const override;
  std::vector<Root> roots(const std::string& version) const override;

 private:
  std::vector<std::pair<std::string, std::vector<Root>>> versions_;
};

}  // namespace workspace
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_WORKSPACE_HANDEDVERSIONS_HPP
