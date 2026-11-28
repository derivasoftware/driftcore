#ifndef SKETCH_SEVERITIES_HPP
#define SKETCH_SEVERITIES_HPP

#include "drift/core/finding/SeverityTable.hpp"

namespace sketch {

/// sketch's severities (DS-646): error fails; warning does not; note does not, is kept apart, and an editor shows it
/// as a hint.
inline drift::core::finding::SeverityTable severities() {
  return drift::core::finding::SeverityTable({
      {"error", true, false, "error"},
      {"warning", false, false, "warning"},
      {"note", false, true, "hint"},
  });
}

}  // namespace sketch

#endif  // SKETCH_SEVERITIES_HPP
