#ifndef DRIFTCORE_FINDING_CODEROW_HPP
#define DRIFTCORE_FINDING_CODEROW_HPP

#include <string>

#include "drift/core/finding/SeverityId.hpp"

namespace drift {
namespace core {
namespace finding {

/// The columns every language's catalogue row has (DriftSpec's CodeSpec, DS-379), over the language's Code enum. A
/// language that says more of a code derives its row from it: `struct CauseRow : CodeRow<Code> { Phase phase;
/// std::string messageForm; };`, and its catalogue is a Catalogue<Code, CauseRow>.
template <class Code>
struct CodeRow {
  Code id;
  std::string code;  ///< as it is printed: E-SYNTAX
  SeverityId severity;
  std::string meaning;
  std::string fix;
};

}  // namespace finding
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_FINDING_CODEROW_HPP
