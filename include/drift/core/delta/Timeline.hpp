#ifndef DRIFTCORE_DELTA_TIMELINE_HPP
#define DRIFTCORE_DELTA_TIMELINE_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "drift/core/delta/Between.hpp"
#include "drift/core/delta/History.hpp"
#include "drift/core/delta/Lives.hpp"
#include "drift/core/delta/Ladder.hpp"
#include "drift/core/delta/Rule.hpp"
#include "drift/core/delta/Patch.hpp"
#include "drift/core/delta/Snapshot.hpp"
#include "drift/core/facts/FactBase.hpp"
#include "drift/core/memory/Strings.hpp"

namespace drift {
namespace core {
namespace delta {

/// The versions of a model as patches from nothing (DS-1039), every text held once, in the order the caller hands
/// them: which revisions and in what order (first-parent on a git line) is the caller's. A version equal to the last
/// adds no step; its revision names the last step too. Between two versions is taken directly from the two; a key's
/// history is composed along the steps, following the key as written.
class Timeline {
 public:
  static constexpr std::uint32_t none() noexcept { return drift::core::memory::Strings::none(); }

  /// A timeline that follows a key as written.
  Timeline();
  /// A timeline that matches each version with the one before by the ladder, so a history follows a key across a
  /// rename or a revision. The ladder outlives it.
  explicit Timeline(const Ladder& ladder);
  /// The next version, sealed, as a step; false when it equals the last, which then answers for its revision too. A
  /// version not sealed is std::invalid_argument.
  bool append(std::string revision, drift::core::facts::FactBase next);
  /// The same, handing out the ladder's pairs between the last version and this one, so a caller that reads the step
  /// does not match the two again (DS-1279): set when the version is a step after the first and there is a ladder,
  /// none otherwise.
  bool append(std::string revision, drift::core::facts::FactBase next, std::optional<Correspondence>& out_pairs);
  /// The same from sides the caller built with this timeline's ladder and holds (DS-1280): `next` is the next version,
  /// and `last` the side it handed in as `next` for the last step, still held unchanged; none for the first version.
  /// The timeline then neither writes the last version out from its ids nor builds a side twice. Sides handed to a
  /// timeline with no ladder, or none for the last version after the first, are std::invalid_argument.
  bool append(std::string revision, const LadderSide* last, const LadderSide& next, std::optional<Correspondence>& out_pairs);
  std::uint32_t steps() const noexcept { return static_cast<std::uint32_t>(steps_.size()); }
  /// The revisions a step answers for, its own first.
  const std::vector<std::string>& revisions(std::uint32_t step) const;
  /// The step a revision names; none() when it names none.
  std::uint32_t stepOf(std::string_view revision) const noexcept;
  /// The version at a step, sealed. A step past the last is std::invalid_argument.
  drift::core::facts::FactBase at(std::uint32_t step) const;
  /// What changed between two steps, taken directly from the two versions. A step past the last is
  /// std::invalid_argument.
  Between between(std::uint32_t earlier, std::uint32_t later) const;
  /// The steps that added, changed, moved or removed the key, in order; composed. Given the ladder, it goes back
  /// through the pairs to the key's first one and on under every later one (Matched). A key freed and written again
  /// later is read as the same entity: the history of an older key paired into it comes along.
  History history(std::string_view key) const;
  /// When each box lived (DS-1082): a box is an entity of one of the kinds given, followed across the ladder's pairs as
  /// its history is; and, step by step, the boxes the step touched, a member's change lighting its box. One walk of
  /// the steps it holds; no version is written out.
  Lives lives(const std::vector<std::string>& boxKinds) const;
  /// What it holds, in bytes: its names, its patches, its revisions and the last version, kept as ids to take the next
  /// patch from.
  std::size_t bytes() const noexcept;

 private:
  using FieldWord = std::tuple<std::uint32_t, std::uint32_t, drift::core::facts::FieldClass>;  // kind, name, class
  using Values = std::vector<std::pair<std::uint32_t, std::uint32_t>>;                         // field name, text

  /// The content fields whose text changed, appeared or went, with kind and parent, by name in byte order; and
  /// whether a cosmetic one did, in out_moved. A restated field is neither: it tells another again (DS-1206).
  std::vector<std::string> changed(const std::vector<FieldWord>& words, std::uint32_t kindBefore,
                                   std::uint32_t parentBefore, const Values& before, std::uint32_t kindAfter,
                                   std::uint32_t parentAfter, const Values& after, bool& out_moved) const;
  static bool cosmetic(const std::vector<FieldWord>& words, std::uint32_t kind, std::uint32_t field);
  /// Whether a kind's field is restated: never a change of its own nor a move (DS-1206).
  static bool restated(const std::vector<FieldWord>& words, std::uint32_t kind, std::uint32_t field);
  /// One append: the last version from `lastSide` when the caller holds it, else written out from the ids; matched
  /// from the sides when both are handed in.
  bool step(std::string revision, const LadderSide* lastSide, const drift::core::facts::FactBase& next,
            const LadderSide* nextSide, std::optional<Correspondence>& out_pairs);
  /// The pairs a step keeps: those whose keys differ, from the ladder's correspondence, as ids.
  void keepPairs(const Correspondence& correspondence);
  /// The row of a step's pair from (to) a key; none() when it has none.
  std::uint32_t pairFrom(std::uint32_t step, std::uint32_t key) const noexcept;
  std::uint32_t pairTo(std::uint32_t step, std::uint32_t key) const noexcept;

  drift::core::memory::Strings names_;
  std::vector<Patch> steps_;                      // step 0 moves nothing to the first version
  std::vector<std::vector<std::string>> revisions_;
  Snapshot tip_;                                  // the last version, as ids
  const Ladder* ladder_ = nullptr;                // none: keys as written
  std::vector<std::uint32_t> pairEnd_;            // step s's pairs end here
  std::vector<std::uint32_t> pairFrom_;           // a pair whose keys differ: the earlier key, the later, its rule
  std::vector<std::uint32_t> pairTo_;
  std::vector<Rule> pairRule_;
  std::vector<std::uint8_t> pairProposed_;        // waits for a person
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_TIMELINE_HPP
