#ifndef DRIFTCORE_DELTA_LADDER_HPP
#define DRIFTCORE_DELTA_LADDER_HPP

#include "drift/core/delta/Correspondence.hpp"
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

 private:
  const drift::core::exec::IExecutor& executor_;
  const IMatchHints& hints_;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_LADDER_HPP
