#ifndef DRIFTSPEC_GRAPH_FINDING_HPP
#define DRIFTSPEC_GRAPH_FINDING_HPP

#include <cstddef>
#include <string>

#include "ds/graph/Graph.hpp"

namespace ds {
namespace graph {

/// How much a finding weighs: an error fails the check, a warning does not, coverage is what is not yet written.
enum class Severity : std::size_t { error, warning, coverage };

/// One finding, of the core's codes or a domain's: its code as printed, its severity, what it says, where, and the
/// identity of what it is about.
struct Finding {
  std::string code;
  Severity severity = Severity::error;
  std::string message;
  Location location;
  std::string subject = {};
};

/// The codes the core's rule engine reports, in the order of the catalogue below. A domain keeps its own codes.
enum class RuleCode : std::size_t {
  E_RULE_UNKNOWN,
  E_RULE_ARITY,
  E_RULE_UNSAFE,
  E_RULE_UNSTRATIFIED,
  E_RULE_RESERVED,
  E_RULE_PATTERN,
  E_RULE_BROKEN,
  W_RULE_NEVER_MATCHES,
};

/// A finding of the rule engine, made from its code: the code as printed and its severity come from the catalogue.
Finding finding(RuleCode code, const std::string& message, const Location& location, const std::string& subject = {});

}  // namespace graph
}  // namespace ds

#endif  // DRIFTSPEC_GRAPH_FINDING_HPP
