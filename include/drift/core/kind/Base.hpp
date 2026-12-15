#ifndef DRIFTCORE_KIND_BASE_HPP
#define DRIFTCORE_KIND_BASE_HPP

#include <cstdint>

namespace drift {
namespace core {
namespace kind {

/// A kind as the table holds it: its place, given in the order the table interned it, the core's bases first
/// (METADOMAIN-2 §1). A place is the run's: what names a kind across workspaces and processes is its qualified name.
using KindId = std::uint32_t;

/// The base kinds of entities the core declares, which every domain's kinds extend; their values are their places, the
/// first the table interns, in this order. The top five are the categories of what a design is made of (DS-427).
enum class Base : KindId {
  Entity,
  Structure,
  Container,
  Classifier,
  Feature,
  Property,
  Operation,
  Artefact,
  Behaviour,
  Step,
  Logic,
  View,
};

/// The base kinds of relations the core declares; a domain's relations extend them.
enum class BaseRelation : KindId {
  Relation,
  Contains,
  Depends,
  Traces,
};

constexpr KindId id(Base base) { return static_cast<KindId>(base); }
constexpr KindId id(BaseRelation base) { return static_cast<KindId>(base); }

}  // namespace kind
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_KIND_BASE_HPP
