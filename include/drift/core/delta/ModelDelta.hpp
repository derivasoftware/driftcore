#ifndef DRIFTCORE_DELTA_MODELDELTA_HPP
#define DRIFTCORE_DELTA_MODELDELTA_HPP

#include <string>
#include <vector>

#include "drift/core/delta/EntityChange.hpp"
#include "drift/core/delta/FindingChange.hpp"
#include "drift/core/delta/RelationChange.hpp"
#include "drift/core/emit/Sink.hpp"

namespace drift {
namespace core {
namespace delta {

/// What changed between two versions of a model (DS-1036), keyed by identity key and knowing no tool: entities added,
/// removed, changed (with the fields that changed) and moved (only where they are written changed); relations and
/// findings added and removed, counted. Every list is in byte order of its keys, so one pair of versions gives one
/// delta byte for byte.
struct ModelDelta {
  std::vector<std::string> added;
  std::vector<std::string> removed;
  std::vector<EntityChange> changed;
  std::vector<std::string> moved;
  std::vector<RelationChange> relationsAdded;
  std::vector<RelationChange> relationsRemoved;
  std::vector<FindingChange> findingsAdded;
  std::vector<FindingChange> findingsRemoved;
  std::vector<FindingChange> findingsChanged;  ///< the same finding in other words or at another severity (DS-1040)

  /// Whether nothing changed but where things are written.
  bool unchanged() const noexcept;
  /// Writes it into a sink as one record: entities {added, changed, moved, removed}, findings {added, changed, removed} and
  /// relations {added, removed}, every record's fields in byte order, as a sink asks.
  void emit(drift::core::emit::ISink& sink) const;

 private:
  static void keys(drift::core::emit::ISink& sink, const std::vector<std::string>& keys);
  static void relations(drift::core::emit::ISink& sink, const std::vector<RelationChange>& relations);
  static void findings(drift::core::emit::ISink& sink, const std::vector<FindingChange>& findings);
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_MODELDELTA_HPP
