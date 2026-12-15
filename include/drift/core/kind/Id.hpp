#ifndef DRIFTSPEC_KIND_ID_HPP
#define DRIFTSPEC_KIND_ID_HPP

#include <functional>
#include <string>
#include <utility>

namespace ds {
namespace kind {

/// The identifier every entity inherits (driftcore, BASE-KINDS.md): its identity as the domain writes it, a qualified
/// name or an artefact's id. A type of its own, so an identity is never mistaken for any other text, and a domain
/// written in C++ (driftdomain) declares its entities with it.
struct Id {
  std::string value;

  Id() = default;
  explicit Id(std::string text) : value(std::move(text)) {}
  bool empty() const { return value.empty(); }
  friend bool operator==(const Id& a, const Id& b) { return a.value == b.value; }
  friend bool operator!=(const Id& a, const Id& b) { return a.value != b.value; }
  friend bool operator<(const Id& a, const Id& b) { return a.value < b.value; }
};

}  // namespace kind
}  // namespace ds

template <>
struct std::hash<ds::kind::Id> {
  std::size_t operator()(const ds::kind::Id& id) const noexcept { return std::hash<std::string>{}(id.value); }
};

#endif  // DRIFTSPEC_KIND_ID_HPP
