#ifndef DRIFTCORE_KIND_BASES_HPP
#define DRIFTCORE_KIND_BASES_HPP

#include <string>

#include "drift/core/kind/Id.hpp"

namespace drift {
namespace core {
namespace kind {

/// The base kinds as C++ types (METADOMAIN-2 §1): what a domain written in C++ inherits, one base each, and the traits
/// it mixes in. `struct Requirement : Static, Lifecycle` declares a kind under static with a lifecycle. The kind table
/// is where the bases are written (CoreBases.cpp); these types follow it, and a test holds them to it.
///
/// What every entity carries, whatever its base: its identity, its name and what holds it. Not a kind of the table.
struct Entity {
  Id id;
  std::string name;
  std::string scope;  ///< the identity of what holds it, as written; "" at the top
};
struct Static : Entity {};
struct Dynamic : Entity {};
struct Logic : Entity {};
struct View : Entity {
  std::string include;
  std::string exclude;
  std::string depth;
};
/// An entity under finding. Not named Finding: that is the core's finding type (drift::core::finding::Finding).
struct FindingEntity : Entity {};

/// The lifecycle trait: what was the artefact base, now carried beside any base.
struct Lifecycle {
  std::string status;
  std::string revision;
  std::string text;
};

}  // namespace kind
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_KIND_BASES_HPP
