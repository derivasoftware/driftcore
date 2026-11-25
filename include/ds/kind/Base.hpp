#ifndef DRIFTSPEC_KIND_BASE_HPP
#define DRIFTSPEC_KIND_BASE_HPP

#include <cstdint>

namespace ds {
namespace kind {

/// A kind as the engine reads it: a small number, the place of the kind in its table (driftcore).
using KindId = std::uint16_t;

/// The base kinds of entities the core declares, which every domain's kinds extend (driftcore, BASE-KINDS.md). Their
/// values are their ids in every entity table, in the order the table registers them; the top five are the
/// categories of what a design is made of (DS-427).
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

}  // namespace kind
}  // namespace ds

#endif  // DRIFTSPEC_KIND_BASE_HPP
