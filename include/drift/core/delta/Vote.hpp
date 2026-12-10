#ifndef DRIFTCORE_DELTA_VOTE_HPP
#define DRIFTCORE_DELTA_VOTE_HPP

#include <cstdint>

namespace drift {
namespace core {
namespace delta {

/// An unpaired entity's best candidate by anchored neighbours (REQ-01473-1): the candidate's row in the version after
/// (none when there is no clear best), how many anchored neighbours they share, and how many candidates there were.
struct Vote {
  static constexpr std::uint32_t kNone = 0xffffffffu;
  std::uint32_t after = kNone;
  std::uint32_t anchors = 0;
  std::uint32_t candidates = 0;
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_VOTE_HPP
