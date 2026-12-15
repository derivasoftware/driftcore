#ifndef DRIFTCORE_KIND_COREBASES_HPP
#define DRIFTCORE_KIND_COREBASES_HPP

#include <vector>

#include "drift/core/kind/Base.hpp"
#include "drift/core/kind/Trait.hpp"

namespace drift {
namespace core {
namespace kind {

/// The core's base kinds of entities, in the order the table interns them (METADOMAIN-2 §1, Owner 2026-12-15: "the
/// base that makes most sense now, re-evaluate later"): the perspectives static, dynamic and logic, beside view and
/// finding, each a root.
const std::vector<Base>& entityBases();
/// The core's base kinds of relations, the cross-perspective ones, each a root: of (dynamic to static), constrains
/// (logic to static or dynamic), traces (from an entity with a lifecycle), shows (view to anything), about and
/// raised-by (a finding's).
const std::vector<Base>& relationBases();
/// The traits the core declares: lifecycle.
const std::vector<Trait>& coreTraits();

}  // namespace kind
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_KIND_COREBASES_HPP
