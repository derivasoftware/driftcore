#ifndef DRIFTCORE_DELTA_TIMELINE_HPP
#define DRIFTCORE_DELTA_TIMELINE_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "drift/core/delta/Between.hpp"
#include "drift/core/delta/History.hpp"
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

  Timeline();
  /// The next version, sealed, as a step; false when it equals the last, which then answers for its revision too. A
  /// version not sealed is std::invalid_argument.
  bool append(std::string revision, drift::core::facts::FactBase next);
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
  /// The steps that added, changed, moved or removed the key as written, in order; composed.
  History history(std::string_view key) const;
  /// What it holds, in bytes: its names, its patches, its revisions and the last version, kept as ids to take the next
  /// patch from.
  std::size_t bytes() const noexcept;

 private:
  using FieldWord = std::tuple<std::uint32_t, std::uint32_t, drift::core::facts::FieldClass>;  // kind, name, class
  using Values = std::vector<std::pair<std::uint32_t, std::uint32_t>>;                         // field name, text

  /// The content fields whose text changed, appeared or went, with kind and parent, by name in byte order; and
  /// whether a cosmetic one did, in out_moved.
  std::vector<std::string> changed(const std::vector<FieldWord>& words, std::uint32_t kindBefore,
                                   std::uint32_t parentBefore, const Values& before, std::uint32_t kindAfter,
                                   std::uint32_t parentAfter, const Values& after, bool& out_moved) const;
  static bool cosmetic(const std::vector<FieldWord>& words, std::uint32_t kind, std::uint32_t field);

  drift::core::memory::Strings names_;
  std::vector<Patch> steps_;                      // step 0 moves nothing to the first version
  std::vector<std::vector<std::string>> revisions_;
  Snapshot tip_;                                  // the last version, as ids
};

}  // namespace delta
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_DELTA_TIMELINE_HPP
