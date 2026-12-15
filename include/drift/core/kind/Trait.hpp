#ifndef DRIFTCORE_KIND_TRAIT_HPP
#define DRIFTCORE_KIND_TRAIT_HPP

#include <string>
#include <vector>

namespace drift {
namespace core {
namespace kind {

/// A trait as the core declares it (METADOMAIN-2 §1): a set of fields a kind of any base may carry beside its parent.
/// `lifecycle` (status, revision, text) is what was the artefact base: a requirement leans static, a use case dynamic
/// and a constraint logic, all three with a lifecycle, and an entity with one is what `traces` leaves from.
struct Trait {
  std::string name;
  std::vector<std::string> fields;
};

}  // namespace kind
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_KIND_TRAIT_HPP
