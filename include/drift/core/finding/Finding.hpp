#ifndef DRIFTCORE_FINDING_FINDING_HPP
#define DRIFTCORE_FINDING_FINDING_HPP

#include <string>

#include "drift/core/finding/Location.hpp"
#include "drift/core/finding/SeverityId.hpp"

namespace drift {
namespace core {
namespace finding {

/// One finding, made by Catalogue::finding from its code (DS-379). Its severity is an id of the catalogue's table:
/// what it is called, whether it fails, is the table's row (Catalogue::severityOf), never a copy held here.
struct Finding {
  std::string code;  ///< as it is printed: W-REF-UNDECLARED
  SeverityId severity;
  std::string message;
  Location location;
  std::string subject;  ///< the entity it is about, by identity; "" for a file or a word (DS-426)
};

}  // namespace finding
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FINDING_FINDING_HPP
