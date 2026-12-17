#include "drift/core/delta/Ladder.hpp"

#include "drift/core/delta/LadderRun.hpp"
#include "drift/core/delta/LadderSide.hpp"

namespace drift {
namespace core {
namespace delta {

Ladder::Ladder(const exec::IExecutor& executor, const IMatchHints& hints) : executor_(executor), hints_(hints) {}

Correspondence Ladder::match(const facts::FactBase& before, const facts::FactBase& after) const {
  const LadderSide a(before, hints_, Side::Before);
  const LadderSide b(after, hints_, Side::After);
  return matchSides(a, b);
}

std::unique_ptr<LadderSide> Ladder::side(const facts::FactBase& facts, Side side) const {
  return std::make_unique<LadderSide>(facts, hints_, side);
}

Correspondence Ladder::matchSides(const LadderSide& before, const LadderSide& after) const {
  return LadderRun(before, after, hints_, executor_).run();
}

}  // namespace delta
}  // namespace core
}  // namespace drift
