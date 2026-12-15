#include "drift/core/kind/CoreBases.hpp"

namespace drift {
namespace core {
namespace kind {

// The one place the core's bases are written (METADOMAIN-2 §1). Changing the bases is an edit here and nowhere else:
// the kind table and its tests read these lists, and a domain's kinds come from its .dd, never from C++ types.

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
      {"relation", "", {}},            // the root every relation descends from; no meaning of its own (DS-1203)
      {"of", "relation", {}},          // dynamic to static
      {"constrains", "relation", {}},  // logic to static or dynamic
      {"traces", "relation", {}},      // from an entity with a lifecycle
      {"shows", "relation", {}},       // view to anything
      {"about", "relation", {}},       // a finding's
      {"raised-by", "relation", {}},   // a finding's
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
