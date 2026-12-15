#ifndef DRIFTCORE_RULES_BREACH_HPP
#define DRIFTCORE_RULES_BREACH_HPP

#include <string>
#include <utility>
#include <vector>

#include "drift/core/finding/Location.hpp"

namespace drift {
namespace core {
namespace rules {

/// One break of a rule: what its ranges were bound to, what witnesses the break, and where the rule is written.
struct Breach {
  std::vector<std::pair<std::string, std::string>> bindings;
  std::vector<std::pair<std::string, std::string>> witness;
  drift::core::finding::Location location;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_BREACH_HPP
