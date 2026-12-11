#ifndef DRIFTCORE_DELTA_CORRESPONDENCE_HPP
#define DRIFTCORE_DELTA_CORRESPONDENCE_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "drift/core/delta/Merge.hpp"
#include "drift/core/delta/Pair.hpp"
#include "drift/core/emit/Sink.hpp"

namespace drift {
namespace core {
namespace delta {

/// Which entity of one version is which of the next (REQ-01470-1): the pairs, each with what found it, sorted by the
/// key before; and the keys of each side left unpaired, sorted. A value: made once by the ladder, then read.
class Correspondence {
 public:
  Correspondence(std::vector<Pair> pairs, std::vector<std::string> unpairedBefore,
                 std::vector<std::string> unpairedAfter, std::vector<Merge> merges = {});

  const std::vector<Pair>& pairs() const noexcept { return pairs_; }
  const std::vector<std::string>& unpairedBefore() const noexcept { return unpairedBefore_; }
  const std::vector<std::string>& unpairedAfter() const noexcept { return unpairedAfter_; }
  /// Several keys before become one after (REQ-01496-1), sorted by the key after; their keys are in no pair and not
  /// unpaired.
  const std::vector<Merge>& merges() const noexcept { return merges_; }
  std::optional<std::string_view> afterOf(std::string_view before) const;   ///< none when unpaired
  std::optional<std::string_view> beforeOf(std::string_view after) const;   ///< none when unpaired
  /// The key after that `before` became: its pair's, or else the merge's it is in when that merge's after holds one
  /// key (DS-1077); none when it is in neither.
  std::optional<std::string_view> followed(std::string_view before) const;
  std::uint32_t proposed() const noexcept;                                   ///< how many pairs wait for a person
  /// Written as one record: the pairs in order, each with its after, before, evidence, level, proposed and rule, then
  /// the unpaired keys of each side; fields by name, as ModelDelta writes its own.
  void emit(drift::core::emit::ISink& sink) const;

 private:
  std::vector<Pair> pairs_;                    // sorted by before
  std::vector<std::uint32_t> byAfter_;         // pair rows sorted by after
  std::vector<std::string> unpairedBefore_;
  std::vector<std::string> unpairedAfter_;
  std::vector<Merge> merges_;                  // sorted by after
  std::vector<std::pair<std::uint32_t, std::uint32_t>> mergedBefore_;  // (merge, key) rows sorted by the key before
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_CORRESPONDENCE_HPP
