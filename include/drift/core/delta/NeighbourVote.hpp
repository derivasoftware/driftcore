#ifndef DRIFTCORE_DELTA_NEIGHBOURVOTE_HPP
#define DRIFTCORE_DELTA_NEIGHBOURVOTE_HPP

#include <cstdint>
#include <string_view>
#include <tuple>
#include <vector>

#include "drift/core/delta/IMatchHints.hpp"
#include "drift/core/delta/LadderSide.hpp"
#include "drift/core/delta/Vote.hpp"
#include "drift/core/exec/IUnit.hpp"
#include "drift/core/exec/Slots.hpp"

namespace drift {
namespace core {
namespace delta {

/// The anchored-neighbour vote of one unpaired entity (REQ-01473-1, REQ-01475-1): a unit of an exec phase. Unit i
/// reads the pairs so far (read-only for the phase) and writes only slot i, so the votes are the same at any number
/// of jobs. A vote counts the neighbours a candidate shares through pairs already made, of a compatible kind and the
/// same perspective; the best wins only with two anchors, or one and the same name, and never on a tie.
class NeighbourVote : public drift::core::exec::IUnit {
 public:
  /// (relation, direction, anchor row after, candidate row after), sorted.
  using Index = std::vector<std::tuple<std::string_view, char, std::uint32_t, std::uint32_t>>;

  NeighbourVote(const LadderSide& before, const LadderSide& after, const IMatchHints& hints,
                const std::vector<std::uint32_t>& pairBefore, const std::vector<std::tuple<std::string_view, char, std::uint32_t, std::uint32_t>>& index,
                const std::vector<std::uint32_t>& voters, drift::core::exec::Slots<Vote>& out_votes);
  void run(std::size_t i, std::size_t worker) const override;

 private:
  const LadderSide& before_;
  const LadderSide& after_;
  const IMatchHints& hints_;
  const std::vector<std::uint32_t>& pairBefore_;   // by row before: its pair after, or none
  const std::vector<std::tuple<std::string_view, char, std::uint32_t, std::uint32_t>>& index_;
  const std::vector<std::uint32_t>& voters_;       // rows before, sorted by key
  drift::core::exec::Slots<Vote>& votes_;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_NEIGHBOURVOTE_HPP
