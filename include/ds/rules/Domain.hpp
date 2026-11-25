#ifndef DRIFTSPEC_RULES_DOMAIN_HPP
#define DRIFTSPEC_RULES_DOMAIN_HPP

#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "ds/graph/Formula.hpp"
#include "ds/graph/Graph.hpp"
#include "ds/kind/Base.hpp"
#include "ds/rules/Names.hpp"

namespace ds {
namespace rules {

/// What the rule engine reads of a domain (driftcore): its graph, its formulas by the identity of what writes each, how
/// its names resolve, and two optional answers only some domains give.
struct Domain {
  const graph::Graph& graph;
  const std::map<std::string, graph::Formula>& formulas;
  const INames& names;
  /// What a call passes, each parameter of what it calls with the argument in its place, as `arg` reads it; none when
  /// the domain has no calls.
  std::function<std::vector<std::pair<std::string, std::string>>(const std::string& call)> argsTo = {};
  /// Whether a relation may leave (from) or reach an entity of a kind; every relation joins every kind when the domain
  /// says nothing. A literal it rules out is reported as never matching.
  std::function<bool(const std::string& relation, kind::KindId kind, bool from)> joins = {};
  /// The box an entity was written in, from its scope, for one that hangs from nothing by contains (an artefact
  /// written inside a module); the scope as it is when the domain says nothing. DriftSpec strips its trailing @ or :.
  std::function<std::string(const std::string& scope)> boxOf = {};
};

}  // namespace rules
}  // namespace ds

#endif  // DRIFTSPEC_RULES_DOMAIN_HPP
