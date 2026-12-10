#ifndef DRIFTCORE_DELTA_NOHINTS_HPP
#define DRIFTCORE_DELTA_NOHINTS_HPP

#include <string>
#include <string_view>

#include "drift/core/delta/IMatchHints.hpp"

namespace drift {
namespace core {
namespace delta {

/// The hints of a tool that gives none (REQ-01474-1): a key is its own name, nothing has a lineage, and a kind is
/// related to itself only.
class NoHints : public IMatchHints {
 public:
  std::string name(std::string_view key, std::string_view kind) const override;
  std::string lineage(std::string_view key, std::string_view kind) const override;
  bool related(std::string_view kindBefore, std::string_view kindAfter) const override;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_NOHINTS_HPP
