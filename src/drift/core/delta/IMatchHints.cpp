#include "drift/core/delta/IMatchHints.hpp"

namespace drift {
namespace core {
namespace delta {

std::string IMatchHints::name(Side, std::string_view key, std::string_view kind) const { return name(key, kind); }

std::string IMatchHints::lineage(Side, std::string_view key, std::string_view kind) const { return lineage(key, kind); }

bool IMatchHints::inheritsFrom(std::string_view, std::string_view) const { return false; }  // the tool did not say

}  // namespace delta
}  // namespace core
}  // namespace drift
