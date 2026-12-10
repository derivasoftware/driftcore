#include "drift/core/delta/FindingCauses.hpp"

#include <algorithm>

namespace drift {
namespace core {
namespace delta {

void FindingCauses::attribute(ModelDelta& delta, const drift::core::facts::Frame& before,
                              const drift::core::facts::Frame& after) {
  const bool engine = before.tool != after.tool || before.engine != after.engine;
  const std::vector<std::string> changed = changedKeys(delta);
  for (auto* list : {&delta.findingsAdded, &delta.findingsRemoved, &delta.findingsChanged})
    for (FindingChange& finding : *list) explain(finding, changed, engine);
}

std::string FindingCauses::causeOf(bool facts, bool engine) {
  if (facts && engine) return "both";
  if (facts) return "facts";
  if (engine) return "engine";
  return "unexplained";
}

std::vector<std::string> FindingCauses::changedKeys(const ModelDelta& delta) {
  std::vector<std::string> out(delta.added.begin(), delta.added.end());
  out.insert(out.end(), delta.removed.begin(), delta.removed.end());
  for (const EntityChange& c : delta.changed) out.push_back(c.key);
  for (const auto* list : {&delta.relationsAdded, &delta.relationsRemoved})
    for (const RelationChange& r : *list) out.push_back(r.from), out.push_back(r.to);
  std::sort(out.begin(), out.end());
  out.erase(std::unique(out.begin(), out.end()), out.end());
  return out;
}

void FindingCauses::explain(FindingChange& finding, const std::vector<std::string>& changed, bool engine) {
  finding.keys.clear();
  const auto touch = [&](const std::string& key) {
    if (!key.empty() && std::binary_search(changed.begin(), changed.end(), key)) finding.keys.push_back(key);
  };
  touch(finding.subject);
  for (const std::string& key : finding.bound) touch(key);
  std::sort(finding.keys.begin(), finding.keys.end());
  finding.keys.erase(std::unique(finding.keys.begin(), finding.keys.end()), finding.keys.end());
  finding.cause = causeOf(!finding.keys.empty(), engine);
}

}  // namespace delta
}  // namespace core
}  // namespace drift
