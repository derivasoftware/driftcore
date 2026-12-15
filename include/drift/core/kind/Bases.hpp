#ifndef DRIFTCORE_KIND_BASES_HPP
#define DRIFTCORE_KIND_BASES_HPP

#include <string>

#include "drift/core/kind/Base.hpp"
#include "drift/core/kind/Id.hpp"

namespace drift {
namespace core {
namespace kind {

/// The base kinds as C++ types (driftcore, doc/SHAPE-base-kinds.md): what a domain written in C++ inherits, one parent each, as
/// the kind table declares them. `struct Class : drift::core::kind::Classifier` declares a kind under classifier; driftdomain
/// reads `: Base` from the headers to make the domain's kind table. Every entity inherits its Id.
struct Entity {
  Id id;
  std::string name;
  std::string scope;  ///< the identity of what holds it, as written; "" at the top
};
struct Structure : Entity {};
struct Container : Structure {};
struct Classifier : Structure {};
struct Feature : Structure {};
struct Property : Feature {};
struct Operation : Feature {};
struct Artefact : Entity {
  std::string status;
  std::string revision;
  std::string text;
};
struct Behaviour : Entity {};
struct Step : Behaviour {};
struct Logic : Entity {};
struct View : Entity {
  std::string include;
  std::string exclude;
  std::string depth;
};

}  // namespace kind
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_KIND_BASES_HPP
