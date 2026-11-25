#ifndef DRIFTSPEC_QUERY_PATTERN_HPP
#define DRIFTSPEC_QUERY_PATTERN_HPP

#include <string>

#include "ds/graph/Graph.hpp"

namespace ds {
namespace query {

/// One pattern of a view's include or exclude, read once (DS-212, DS-385), in the core (driftcore): an identity; a
/// prefix with * over the identity or the scope; a container named as such, which takes what it holds at any depth
/// (any kind below the base container, of any domain); or a template written without its arity. The separator between
/// a scope and what it holds is the domain's ("::" in DriftSpec).
class Pattern {
 public:
  Pattern(const graph::Graph& graph, std::string text, std::string separator = "::");
  /// Whether `entity` falls under the pattern.
  bool takes(const graph::Entity& entity) const;

 private:
  std::string text_;
  bool prefix_ = false;     // written with a * at the end
  bool container_ = false;  // names an entity whose kind is-a container
  std::string start_;       // a prefix: what comes before the *; a container: it and the separator after it
  std::string whole_;       // a prefix ending in the separator: the container before it, whose own entities it takes
};

}  // namespace query
}  // namespace ds

#endif  // DRIFTSPEC_QUERY_PATTERN_HPP
