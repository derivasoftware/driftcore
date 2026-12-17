#ifndef DRIFTCORE_DELTA_LADDER_HPP
#define DRIFTCORE_DELTA_LADDER_HPP

#include <memory>

#include "drift/core/delta/Correspondence.hpp"
#include "drift/core/delta/LadderSide.hpp"
#include "drift/core/delta/Side.hpp"
#include "drift/core/delta/IMatchHints.hpp"
#include "drift/core/exec/IExecutor.hpp"
#include "drift/core/facts/FactBase.hpp"

namespace drift {
namespace core {
namespace delta {

/// The matching ladder (DS-1037, step 3 of driftcore-delta-roadmap.md): which entity of one version is which of the
/// next, from two sealed fact bases, as a Correspondence whose every pair says what found it (REQ-01470-1). Model-
/// agnostic: kinds and names are opaque words; what only the tool knows comes through its IMatchHints. The result is
/// the same whatever order the tool wrote the facts in and at any number of jobs (REQ-01475-1).
class Ladder {
 public:
  Ladder(const drift::core::exec::IExecutor& executor, const IMatchHints& hints);
  Correspondence match(const drift::core::facts::FactBase& before, const drift::core::facts::FactBase& after) const;
  /// One version as this ladder reads it, built once: a caller that walks a line hands each version's side to the
  /// match with the version before and again with the version after, never building it twice (DS-1280). `side` says
  /// which version the hints name it as; a tool whose hints name a version as Before as they named it as After the
  /// step before may hand a side built as After in again as Before.
  std::unique_ptr<LadderSide> side(const drift::core::facts::FactBase& facts, Side side) const;
  /// The same correspondence as from the two fact bases, from their sides built already.
  Correspondence matchSides(const LadderSide& before, const LadderSide& after) const;

 private:
  const drift::core::exec::IExecutor& executor_;
  const IMatchHints& hints_;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_LADDER_HPP
