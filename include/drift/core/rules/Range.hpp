#ifndef DRIFTCORE_RULES_RANGE_HPP
#define DRIFTCORE_RULES_RANGE_HPP

#include <string>
#include <vector>

#include "drift/core/finding/Location.hpp"

namespace drift {
namespace core {
namespace rules {

/// What a range of `for` binds: every entity of a kind, or of any of several (DS-1143), optionally inside a box.
struct Range {
  std::vector<std::string> kinds;  ///< as written, one or more: `function|method`
  std::string variable;
  std::string scope;  ///< as written; "" for the whole model
  drift::core::finding::Location location;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_RANGE_HPP
