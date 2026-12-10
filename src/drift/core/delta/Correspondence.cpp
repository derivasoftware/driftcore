#include "drift/core/delta/Correspondence.hpp"

#include <algorithm>
#include <numeric>
#include <utility>

namespace drift {
namespace core {
namespace delta {

Correspondence::Correspondence(std::vector<Pair> pairs, std::vector<std::string> unpairedBefore,
                               std::vector<std::string> unpairedAfter)
    : pairs_(std::move(pairs)),
      unpairedBefore_(std::move(unpairedBefore)),
      unpairedAfter_(std::move(unpairedAfter)) {
  std::sort(pairs_.begin(), pairs_.end(), [](const Pair& x, const Pair& y) { return x.before < y.before; });
  std::sort(unpairedBefore_.begin(), unpairedBefore_.end());
  std::sort(unpairedAfter_.begin(), unpairedAfter_.end());
  byAfter_.resize(pairs_.size());
  std::iota(byAfter_.begin(), byAfter_.end(), 0u);
  std::sort(byAfter_.begin(), byAfter_.end(),
            [this](std::uint32_t x, std::uint32_t y) { return pairs_[x].after < pairs_[y].after; });
}

std::optional<std::string_view> Correspondence::afterOf(std::string_view before) const {
  auto it = std::lower_bound(pairs_.begin(), pairs_.end(), before,
                             [](const Pair& p, std::string_view k) { return p.before < k; });
  if (it == pairs_.end() || it->before != before) return std::nullopt;
  return std::string_view(it->after);
}

std::optional<std::string_view> Correspondence::beforeOf(std::string_view after) const {
  auto it = std::lower_bound(byAfter_.begin(), byAfter_.end(), after,
                             [this](std::uint32_t row, std::string_view k) { return pairs_[row].after < k; });
  if (it == byAfter_.end() || pairs_[*it].after != after) return std::nullopt;
  return std::string_view(pairs_[*it].before);
}

std::uint32_t Correspondence::proposed() const noexcept {
  return static_cast<std::uint32_t>(
      std::count_if(pairs_.begin(), pairs_.end(), [](const Pair& p) { return p.proposed; }));
}

}  // namespace delta
}  // namespace core
}  // namespace drift
