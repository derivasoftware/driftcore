#ifndef DRIFTCORE_VIEWER_DELTAOVERLAY_HPP
#define DRIFTCORE_VIEWER_DELTAOVERLAY_HPP

#include <map>
#include <set>
#include <string>
#include <vector>

#include "drift/core/delta/Correspondence.hpp"
#include "drift/core/delta/FindingChange.hpp"
#include "drift/core/delta/History.hpp"
#include "drift/core/delta/ModelDelta.hpp"
#include "drift/core/delta/Tick.hpp"
#include "drift/core/emit/Sink.hpp"
#include "drift/core/facts/FactBase.hpp"
#include "drift/core/viewer/LinkMark.hpp"
#include "drift/core/viewer/Mark.hpp"

namespace drift {
namespace core {
namespace viewer {

/// What changed between two versions, laid over the later one's scene (DS-1081, delta roadmap step 8): the marks on
/// its entities and relations, the findings that appeared, went or changed, and the histories of marked keys, beside
/// the scene and never inside it, keyed as the scene's nodes are. It knows no tool: kinds, perspectives and names
/// come from the two fact bases, pairs from the ladder's correspondence.
class DeltaOverlay {
 public:
  /// The overlay of `delta`, taken between `before` and `after`. With `pairs`, a key the ladder paired with another is
  /// renamed (revised under the lineage rule) and the keys merged into one are merged, instead of removed and added.
  /// `nameField` is the field the tool writes an entity's name in: the mark's name, and never one of a rename's fields.
  static DeltaOverlay of(const drift::core::facts::FactBase& before, const drift::core::facts::FactBase& after,
                         const drift::core::delta::ModelDelta& delta, const drift::core::delta::Correspondence* pairs,
                         drift::core::delta::Tick from, drift::core::delta::Tick to, const std::string& nameField = "name");
  /// Keeps a key's history, for the card of that key.
  void history(drift::core::delta::History history);
  const std::vector<Mark>& marks() const noexcept { return marks_; }
  const std::vector<LinkMark>& links() const noexcept { return links_; }
  const drift::core::delta::Tick& from() const noexcept { return from_; }
  const drift::core::delta::Tick& to() const noexcept { return to_; }
  /// Writes it as one record: after and before (each a tick), findings {added, changed, removed}, histories by key,
  /// links and marks; every record's fields in byte order.
  void emit(drift::core::emit::ISink& sink) const;
  /// A perspective's word: static, dynamic, logic or view.
  static std::string perspectiveName(drift::core::facts::Perspective perspective);

 private:
  static Mark entity(const drift::core::facts::FactBase& facts, const std::string& key, const std::string& mark,
                     const std::string& nameField);
  static std::vector<std::string> fieldsChanged(const drift::core::facts::FactBase& before, const std::string& beforeKey,
                                                const drift::core::facts::FactBase& after, const std::string& afterKey,
                                                const drift::core::delta::Correspondence& pairs, const std::string& nameField);
  static void tick(drift::core::emit::ISink& sink, const drift::core::delta::Tick& tick);
  static void findings(drift::core::emit::ISink& sink, const std::vector<drift::core::delta::FindingChange>& findings);
  static void words(drift::core::emit::ISink& sink, const std::vector<std::string>& words);
  static std::string happenedName(drift::core::delta::Happened happened);
  void count();

  drift::core::delta::Tick from_;
  drift::core::delta::Tick to_;
  std::vector<Mark> marks_;
  std::vector<LinkMark> links_;
  std::vector<drift::core::delta::FindingChange> findingsAdded_;
  std::vector<drift::core::delta::FindingChange> findingsChanged_;
  std::vector<drift::core::delta::FindingChange> findingsRemoved_;
  std::map<std::string, drift::core::delta::History> histories_;
};

}  // namespace viewer
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_VIEWER_DELTAOVERLAY_HPP
