#include "drift/core/delta/NeighbourVote.hpp"

#include <algorithm>
#include <tuple>
#include <utility>

#include "drift/core/facts/FactBase.hpp"

namespace drift {
namespace core {
namespace delta {

NeighbourVote::NeighbourVote(const LadderSide& before, const LadderSide& after, const IMatchHints& hints,
                             const std::vector<std::uint32_t>& pairBefore, const std::vector<std::tuple<std::string_view, char, std::uint32_t, std::uint32_t>>& index,
                             const std::vector<std::uint32_t>& voters, exec::Slots<Vote>& out_votes)
    : before_(before),
      after_(after),
      hints_(hints),
      pairBefore_(pairBefore),
      index_(index),
      voters_(voters),
      votes_(out_votes) {}

void NeighbourVote::run(std::size_t i, std::size_t) const {
  const std::uint32_t x = voters_[i];
  std::vector<std::uint32_t> hits;
  for (const Neighbour* nb = before_.neighboursBegin(x); nb != before_.neighboursEnd(x); ++nb) {
    const std::uint32_t anchor = pairBefore_[nb->other];
    if (anchor == facts::FactBase::none()) continue;
    const auto lo = std::make_tuple(nb->relation, nb->direction, anchor, std::uint32_t{0});
    for (auto it = std::lower_bound(index_.begin(), index_.end(), lo);
         it != index_.end() && std::get<0>(*it) == nb->relation && std::get<1>(*it) == nb->direction &&
         std::get<2>(*it) == anchor;
         ++it) {
      const std::uint32_t y = std::get<3>(*it);
      const bool kinds = before_.kind(x) == after_.kind(y) || hints_.related(before_.kind(x), after_.kind(y));
      if (kinds && before_.perspective(x) == after_.perspective(y)) hits.push_back(y);
    }
  }
  if (hits.empty()) return;
  std::sort(hits.begin(), hits.end());
  std::vector<std::pair<std::uint32_t, std::uint32_t>> counted;  // (row after, anchors)
  for (std::uint32_t y : hits) {
    if (!counted.empty() && counted.back().first == y) {
      ++counted.back().second;
    } else {
      counted.emplace_back(y, 1u);
    }
  }
  const std::string& name = before_.name(x);
  std::sort(counted.begin(), counted.end(), [&](const auto& p, const auto& q) {
    if (p.second != q.second) return p.second > q.second;
    const bool ps = after_.name(p.first) == name;
    const bool qs = after_.name(q.first) == name;
    if (ps != qs) return ps;
    return after_.key(p.first) < after_.key(q.first);
  });
  const auto [top, anchors] = counted.front();
  const bool sameName = after_.name(top) == name;
  if (counted.size() > 1 && counted[1].second == anchors &&
      !(sameName && after_.name(counted[1].first) != name)) {
    return;  // a tie: ambiguity, not a match
  }
  if (anchors >= 2 || (anchors >= 1 && sameName)) {
    votes_.at(i) = Vote{top, anchors, static_cast<std::uint32_t>(counted.size())};
  }
}

}  // namespace delta
}  // namespace core
}  // namespace drift
