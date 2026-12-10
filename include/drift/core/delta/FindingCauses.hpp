#ifndef DRIFTCORE_DELTA_FINDINGCAUSES_HPP
#define DRIFTCORE_DELTA_FINDINGCAUSES_HPP

#include <string>
#include <vector>

#include "drift/core/delta/FindingChange.hpp"
#include "drift/core/delta/ModelDelta.hpp"
#include "drift/core/facts/Frame.hpp"

namespace drift {
namespace core {
namespace delta {

/// Why each finding of a delta appeared, went or changed (REQ-01480-1, DS-1040, step 6 of driftcore-delta-roadmap.md).
/// Either the written facts changed: its subject or a key it binds is in the fact delta (an entity added, removed or
/// changed in content, or an end of a relation added or removed; a move alone is no cause, a finding having no place).
/// Or the engine changed: the two frames name another tool or engine version. No rule is read: a tool's own causes,
/// finer than these, stay in the tool.
class FindingCauses {
 public:
  /// Every finding of `delta` given its cause and keys, between the frames of the two versions.
  static void attribute(ModelDelta& delta, const drift::core::facts::Frame& before, const drift::core::facts::Frame& after);
  /// "facts", "engine", "both" or "unexplained".
  static std::string causeOf(bool facts, bool engine);

 private:
  /// The keys of the fact delta, sorted: entities added, removed or changed, and the ends of relations added or removed.
  static std::vector<std::string> changedKeys(const ModelDelta& delta);
  /// Its cause and keys, from the keys of the fact delta and whether the engine changed.
  static void explain(FindingChange& finding, const std::vector<std::string>& changed, bool engine);
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif
