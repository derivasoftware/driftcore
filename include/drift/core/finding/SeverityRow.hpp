#ifndef DRIFTCORE_FINDING_SEVERITYROW_HPP
#define DRIFTCORE_FINDING_SEVERITYROW_HPP

#include <string>

namespace drift {
namespace core {
namespace finding {

/// What one severity means (DS-379): its id is the row's place in the table.
struct SeverityRow {
  std::string name;    ///< as it is printed: error, warning, note
  bool fails;          ///< a finding of it fails the check
  bool keptApart;      ///< its findings are reported apart from the others (a language's coverage)
  std::string editor;  ///< how an editor shows it: error, warning, information or hint
};

}  // namespace finding
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FINDING_SEVERITYROW_HPP
