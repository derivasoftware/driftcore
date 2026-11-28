#ifndef DRIFTSPEC_SEVERITIES_HPP
#define DRIFTSPEC_SEVERITIES_HPP

#include "drift/core/finding/SeverityTable.hpp"

namespace driftspec {

/// DriftSpec's severities, as its Metamodel::buildSeverities writes them (DS-379, DS-386): error fails; warning does
/// not; coverage does not, is kept apart, and an editor shows it as information. The language's data, handed to the
/// core's catalogue (DS-600).
inline drift::core::finding::SeverityTable severities() {
  return drift::core::finding::SeverityTable({
      {"error", true, false, "error"},
      {"warning", false, false, "warning"},
      {"coverage", false, true, "information"},
  });
}

}  // namespace driftspec

#endif  // DRIFTSPEC_SEVERITIES_HPP
