#include "drift/core/kind/CoreBases.hpp"

namespace drift {
namespace core {
namespace kind {

// The one place the core's bases are written (METADOMAIN-2 §1). Changing the bases is an edit here and nowhere else:
// the kind table, its tests and the C++ base types read or check against these lists.

const std::vector<Base>& entityBases() {
  static const std::vector<Base> bases{
      {"static", "", {}},
      {"dynamic", "", {}},
      {"logic", "", {}},
      {"view", "", {"include", "exclude", "depth"}},
      {"finding", "", {}},
  };
  return bases;
}

const std::vector<Base>& relationBases() {
  static const std::vector<Base> bases{
      {"of", "", {}},          // dynamic to static
      {"constrains", "", {}},  // logic to static or dynamic
      {"traces", "", {}},      // from an entity with a lifecycle
      {"shows", "", {}},       // view to anything
      {"about", "", {}},       // a finding's
      {"raised-by", "", {}},   // a finding's
  };
  return bases;
}

const std::vector<Trait>& coreTraits() {
  static const std::vector<Trait> traits{
      {"lifecycle", {"status", "revision", "text"}},
  };
  return traits;
}

}  // namespace kind
}  // namespace core
}  // namespace drift
