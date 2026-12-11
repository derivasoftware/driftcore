#include "drift/core/delta/Correspondence.hpp"

#include <algorithm>
#include <numeric>
#include <utility>

namespace drift {
namespace core {
namespace delta {

Correspondence::Correspondence(std::vector<Pair> pairs, std::vector<std::string> unpairedBefore,
                               std::vector<std::string> unpairedAfter, std::vector<Merge> merges)
    : pairs_(std::move(pairs)),
      unpairedBefore_(std::move(unpairedBefore)),
      unpairedAfter_(std::move(unpairedAfter)),
      merges_(std::move(merges)) {
  for (Merge& m : merges_) std::sort(m.before.begin(), m.before.end());
  std::sort(merges_.begin(), merges_.end(), [](const Merge& x, const Merge& y) { return x.after < y.after; });
  std::sort(pairs_.begin(), pairs_.end(), [](const Pair& x, const Pair& y) { return x.before < y.before; });
  std::sort(unpairedBefore_.begin(), unpairedBefore_.end());
  std::sort(unpairedAfter_.begin(), unpairedAfter_.end());
  byAfter_.resize(pairs_.size());
  std::iota(byAfter_.begin(), byAfter_.end(), 0u);
  std::sort(byAfter_.begin(), byAfter_.end(),
            [this](std::uint32_t x, std::uint32_t y) { return pairs_[x].after < pairs_[y].after; });
  for (std::uint32_t m = 0; m < merges_.size(); ++m)
    for (std::uint32_t k = 0; k < merges_[m].before.size(); ++k) mergedBefore_.emplace_back(m, k);
  std::sort(mergedBefore_.begin(), mergedBefore_.end(), [this](const auto& x, const auto& y) {
    return merges_[x.first].before[x.second] < merges_[y.first].before[y.second];
  });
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

std::optional<std::string_view> Correspondence::followed(std::string_view before) const {
  if (const auto paired = afterOf(before)) return paired;
  auto it = std::lower_bound(mergedBefore_.begin(), mergedBefore_.end(), before,
                             [this](const auto& row, std::string_view k) { return merges_[row.first].before[row.second] < k; });
  if (it == mergedBefore_.end() || merges_[it->first].before[it->second] != before) return std::nullopt;
  const Merge& merge = merges_[it->first];
  if (merge.after.size() != 1) return std::nullopt;  // one entity become several: no single key to follow
  return std::string_view(merge.after.front());
}

void Correspondence::emit(drift::core::emit::ISink& sink) const {
  sink.beginRecord();
  sink.field("merges").beginList();
  for (const Merge& m : merges_) {
    sink.beginRecord();
    for (const auto& [side, keys] : {std::pair{"after", &m.after}, std::pair{"before", &m.before}}) {
      sink.field(side).beginList();
      for (const std::string& key : *keys) sink.value(key);
      sink.endList();
    }
    sink.field("evidence").value(m.evidence);
    sink.field("proposed").boolean(m.proposed);
    sink.field("rule").value(m.ruleName());
    sink.endRecord();
  }
  sink.endList();
  sink.field("pairs").beginList();
  for (const Pair& p : pairs_) {
    sink.beginRecord();
    sink.field("after").value(p.after);
    sink.field("before").value(p.before);
    sink.field("evidence").value(p.evidence);
    sink.field("level").integer(p.level);
    sink.field("proposed").boolean(p.proposed);
    sink.field("rule").value(p.ruleName());
    sink.endRecord();
  }
  sink.endList();
  sink.field("unpaired").beginRecord();
  for (const auto& [side, keys] : {std::pair{"after", &unpairedAfter_}, std::pair{"before", &unpairedBefore_}}) {
    sink.field(side).beginList();
    for (const std::string& key : *keys) sink.value(key);
    sink.endList();
  }
  sink.endRecord();
  sink.endRecord();
}

std::uint32_t Correspondence::proposed() const noexcept {
  return static_cast<std::uint32_t>(
      std::count_if(pairs_.begin(), pairs_.end(), [](const Pair& p) { return p.proposed; }));
}

}  // namespace delta
}  // namespace core
}  // namespace drift
