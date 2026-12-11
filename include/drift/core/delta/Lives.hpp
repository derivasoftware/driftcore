#ifndef DRIFTCORE_DELTA_LIVES_HPP
#define DRIFTCORE_DELTA_LIVES_HPP

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "drift/core/delta/Happened.hpp"
#include "drift/core/emit/Sink.hpp"

namespace drift {
namespace core {
namespace delta {

/// When each box of a model lived over a timeline, and what each step did to the boxes (DS-1082): the union of every
/// version's boxes, one per lineage, so a box the ladder paired across a rename is one box; each with its kind, the box
/// it was last inside, its weight (the most direct members that are no box it held at any step, plus one) and the
/// steps it lived, as [from, to) spans; and per step the boxes it touched, each by the strongest of what happened to it
/// or to a member that is no box (removed, added, matched, changed, moved): a box added inside another touches only
/// itself, and a member moving between boxes touches both. A key is a box or not by the kind it is written with when
/// it appears; a later change of kind keeps it so. A timeline writes it (Timeline::lives); it holds texts, not ids, so
/// it outlives the timeline.
class Lives {
 public:
  static constexpr std::uint32_t none() noexcept { return 0xFFFFFFFFu; }

  std::uint32_t boxes() const noexcept { return static_cast<std::uint32_t>(key_.size()); }
  /// The box's key at its last step.
  std::string_view key(std::uint32_t box) const { return key_.at(box); }
  std::string_view kind(std::uint32_t box) const { return kind_.at(box); }
  /// The box it was last inside; none() at the top.
  std::uint32_t parent(std::uint32_t box) const { return parent_.at(box); }
  std::uint32_t weight(std::uint32_t box) const { return weight_.at(box); }
  /// Its life as [from, to) spans of steps, in order.
  std::vector<std::pair<std::uint32_t, std::uint32_t>> spans(std::uint32_t box) const;
  bool aliveAt(std::uint32_t box, std::uint32_t step) const;

  std::uint32_t steps() const noexcept { return static_cast<std::uint32_t>(revision_.size()); }
  /// The keys it had before each step that renamed it, in order: (step, the key before it). Empty when never renamed.
  std::vector<std::pair<std::uint32_t, std::string_view>> was(std::uint32_t box) const;
  /// The revision a step answers for first.
  std::string_view revision(std::uint32_t step) const { return revision_.at(step); }
  /// The boxes a step touched, ascending, each with the strongest of what happened to it.
  std::vector<std::pair<std::uint32_t, Happened>> touched(std::uint32_t step) const;

  /// The whole, as one record: boxes (key, kind, life, parent or -1, was when it was renamed, weight), steps (their revisions) and touched (per
  /// step, [box, what happened] pairs).
  void write(drift::core::emit::ISink& out_sink) const;

  /// How strong a happening is when two touch one box in one step: removed, added, matched, changed, moved.
  static int strength(Happened happened) noexcept;
  static std::string_view nameOf(Happened happened) noexcept;

 private:
  friend class Timeline;  // writes it in one walk of its steps

  std::vector<std::string> key_;
  std::vector<std::string> kind_;
  std::vector<std::uint32_t> parent_;
  std::vector<std::uint32_t> weight_;
  std::vector<std::uint32_t> spanEnd_;  // box b's spans end here
  std::vector<std::uint32_t> spanFrom_;
  std::vector<std::uint32_t> spanTo_;
  std::vector<std::uint32_t> wasEnd_;  // box b's renames end here
  std::vector<std::uint32_t> wasStep_;
  std::vector<std::string> wasKey_;
  std::vector<std::string> revision_;
  std::vector<std::uint32_t> touchEnd_;  // step s's touched boxes end here
  std::vector<std::uint32_t> touchBox_;
  std::vector<Happened> touchHow_;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_LIVES_HPP
