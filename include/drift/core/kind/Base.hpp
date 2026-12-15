#ifndef DRIFTCORE_KIND_BASE_HPP
#define DRIFTCORE_KIND_BASE_HPP

#include <cstdint>
#include <string>

namespace drift {
namespace core {
namespace kind {

/// A kind's identity, stable across workspaces and processes (driftcore, doc/SHAPE-base-kinds.md): the number of the domain that
/// declares it (high 16 bits) and the index the domain gives it in its own table (low 16 bits). Two domains extending
/// the core apart never collide, whatever order they are loaded in, and a domain that only appends keeps its ids.
using KindId = std::uint32_t;
/// A domain's number, from the registry in doc/SHAPE-base-kinds.md: 0 is the core.
using DomainId = std::uint16_t;

constexpr KindId kindId(DomainId domain, std::uint16_t index) { return (static_cast<KindId>(domain) << 16) | index; }
constexpr DomainId domainOf(KindId kind) { return static_cast<DomainId>(kind >> 16); }
constexpr std::uint16_t indexOf(KindId kind) { return static_cast<std::uint16_t>(kind & 0xFFFFu); }
/// A kind's id as its domain and index, `2:7`: how a refusal names a kind it holds no name for.
inline std::string text(KindId kind) { return std::to_string(domainOf(kind)) + ":" + std::to_string(indexOf(kind)); }

/// The core's domain number.
constexpr DomainId kCore = 0;

/// The base kinds of entities the core declares, which every domain's kinds extend; their values are their ids (domain
/// 0, in this order). The top five are the categories of what a design is made of (DS-427).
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
