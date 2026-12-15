#ifndef DRIFTCORE_RULES_WRITTENCLAUSE_HPP
#define DRIFTCORE_RULES_WRITTENCLAUSE_HPP

#include <string>
#include <vector>

#include "drift/core/finding/Location.hpp"

namespace drift {
namespace core {
namespace rules {

/// One clause line of a rule or a definition as written (DS-1019): its key (for, where, holds, never, if), where the
/// line is written, and where each of its parts is, a range of for or a literal of the others, in the order written.
struct WrittenClause {
  std::string key;
  drift::core::finding::Location location;
  std::vector<drift::core::finding::Location> parts;
};

}  // namespace rules
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_RULES_WRITTENCLAUSE_HPP
