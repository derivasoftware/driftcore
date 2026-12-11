#ifndef DRIFTCORE_DELTA_LADDERRUN_HPP
#define DRIFTCORE_DELTA_LADDERRUN_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "drift/core/delta/Correspondence.hpp"
#include "drift/core/delta/Merge.hpp"
#include "drift/core/delta/IMatchHints.hpp"
#include "drift/core/delta/LadderSide.hpp"
#include "drift/core/delta/Rule.hpp"
#include "drift/core/exec/IExecutor.hpp"

namespace drift {
namespace core {
namespace delta {

/// One run of the ladder over two versions (REQ-01470-1 .. REQ-01475-1): the pairs made so far, and the phases that
/// make them, in the ladder's order. Level 1 pairs equal keys, then lets go of ordered children, whose keys are
/// positions. Level 2 aligns ordered children under paired parents, then pairs unique content and anchored
/// neighbours to a fixpoint, each pair carrying the same-named children under it. Level 3 pairs one lineage on each
/// side, then the fixpoint again. Every walk goes by key, so the run is the same whatever order the facts came in.
class LadderRun {
 public:
  LadderRun(const LadderSide& before, const LadderSide& after, const IMatchHints& hints,
            const drift::core::exec::IExecutor& executor);
  Correspondence run();

 private:
  static constexpr std::uint32_t kNone = drift::core::facts::FactBase::none();   // unpaired
  static constexpr std::size_t kMostCells = 4u << 20;     // the largest alignment table; past it, prefix and suffix only
  const LadderSide& before_;
  const LadderSide& after_;
  const IMatchHints& hints_;
  const drift::core::exec::IExecutor& executor_;
  std::vector<std::uint32_t> pairBefore_;   // by row before: its row after, or none
  std::vector<std::uint32_t> pairAfter_;    // by row after: its row before, or none
  std::vector<std::uint8_t> level_;         // by row before
  std::vector<Rule> rule_;
  std::vector<std::string> evidence_;
  std::vector<std::uint8_t> proposed_;
  std::vector<Merge> merges_;               // several before become one after (REQ-01496-1)
  std::vector<std::uint8_t> mergedBefore_;  // by row before: 1 when in a merge
  std::vector<std::uint8_t> mergedAfter_;   // by row after: 1 when a merge's target

  void take(std::uint32_t x, std::uint32_t y, std::uint8_t level, Rule rule, std::string evidence,
            bool proposed = false);
  void drop(std::uint32_t x);
  bool compatible(std::uint32_t x, std::uint32_t y) const;
  void align(std::uint32_t x, std::uint32_t y);
  void carry(std::uint32_t x, std::uint32_t y, std::uint8_t level);
  std::uint32_t contentRound(std::uint8_t level);
  std::uint32_t neighbourRound(std::uint8_t level);
  void lineageRound();
  std::uint32_t liftRound();
  void fixpoint(std::uint8_t level);
  /// The rows of a side in no pair and no merge, outside any step, by key.
  std::vector<std::uint32_t> unpaired(const LadderSide& side, const std::vector<std::uint32_t>& pairs,
                                      const std::vector<std::uint8_t>& merged) const;
  Correspondence result() const;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_LADDERRUN_HPP
