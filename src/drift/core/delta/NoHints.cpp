#include "drift/core/delta/NoHints.hpp"

namespace drift {
namespace core {
namespace delta {

std::string NoHints::name(std::string_view key, std::string_view) const { return std::string(key); }

std::string NoHints::lineage(std::string_view, std::string_view) const { return {}; }

bool NoHints::related(std::string_view kindBefore, std::string_view kindAfter) const {
  return kindBefore == kindAfter;
}

}  // namespace delta
}  // namespace core
}  // namespace drift
