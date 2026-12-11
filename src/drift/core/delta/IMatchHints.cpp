#include "drift/core/delta/IMatchHints.hpp"

namespace drift {
namespace core {
namespace delta {

bool IMatchHints::inheritsFrom(std::string_view, std::string_view) const { return false; }  // the tool did not say

}  // namespace delta
}  // namespace core
}  // namespace drift
