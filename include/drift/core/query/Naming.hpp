#ifndef DRIFTCORE_QUERY_NAMING_HPP
#define DRIFTCORE_QUERY_NAMING_HPP

#include <string>

namespace drift {
namespace core {
namespace query {

/// How a tool writes its identities, as far as a pattern reads them (REQ-01663-1): what stands between a scope and
/// what it holds ("::" in DriftSpec), and what opens a template's arity ('<' in DriftSpec, `List<T>`).
struct Naming {
  std::string separator;
  char templateMark = '\0';
};

}  // namespace query
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_QUERY_NAMING_HPP
