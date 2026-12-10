#include "drift/core/delta/Pair.hpp"

namespace drift {
namespace core {
namespace delta {

std::string_view Pair::ruleName() const noexcept {
  switch (rule) {
    case Rule::Key:
      return "key";
    case Rule::Aligned:
      return "aligned";
    case Rule::Content:
      return "content";
    case Rule::Carried:
      return "carried";
    case Rule::Neighbours:
      return "neighbours";
    case Rule::Lineage:
      return "lineage";
  }
  return "";
}

}  // namespace delta
}  // namespace core
}  // namespace drift
