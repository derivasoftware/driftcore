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
/// finding, each a root. facts::Perspective (DS-1035, the delta's) is still a list of its own; DS-1207 makes it read
/// these.
const std::vector<Base>& entityBases();
/// The core's base kinds of relations: the root relation, which every relation descends from and which means nothing
/// of its own, so a domain's relation with no cross-perspective base sits under it (DS-1203); then under it the
/// cross-perspective ones: of (dynamic to static), constrains (logic to static or dynamic), traces (from an entity
/// with a lifecycle), shows (view to anything), about and raised-by (a finding's).
const std::vector<Base>& relationBases();
/// The traits the core declares: lifecycle.
const std::vector<Trait>& coreTraits();

}  // namespace kind
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_KIND_COREBASES_HPP
