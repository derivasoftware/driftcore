#ifndef DRIFTSPEC_FINDING_FINDING_HPP
#define DRIFTSPEC_FINDING_FINDING_HPP

#include <string>

#include "ds/finding/Location.hpp"
#include "ds/finding/SeverityId.hpp"

namespace ds {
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
}  // namespace ds

#endif  // DRIFTSPEC_FINDING_FINDING_HPP
